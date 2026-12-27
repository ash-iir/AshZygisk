//! Wire helpers matching `zygiskd/src/utils.c` byte for byte.
//!
//! Integers are native endian and native width (`size_t` is 4 bytes in the
//! 32-bit daemon, 8 in the 64-bit one). A string is a `size_t` length followed
//! by that many bytes, no terminator. A file descriptor travels as one dummy
//! byte with an `SCM_RIGHTS` control message.
//!
//! Unlike the C helpers, every read and write here is exact: a short read or
//! write is an error, never silent success.

use std::io::{self, Read, Write};
use std::mem::size_of;
use std::os::fd::{AsRawFd, FromRawFd, OwnedFd, RawFd};

pub fn read_u8<R: Read>(r: &mut R) -> io::Result<u8> {
    let mut b = [0u8; 1];
    r.read_exact(&mut b)?;
    Ok(b[0])
}

pub fn write_u8<W: Write>(w: &mut W, v: u8) -> io::Result<()> {
    w.write_all(&[v])
}

pub fn read_u32<R: Read>(r: &mut R) -> io::Result<u32> {
    let mut b = [0u8; 4];
    r.read_exact(&mut b)?;
    Ok(u32::from_ne_bytes(b))
}

pub fn write_u32<W: Write>(w: &mut W, v: u32) -> io::Result<()> {
    w.write_all(&v.to_ne_bytes())
}

pub fn read_usize<R: Read>(r: &mut R) -> io::Result<usize> {
    let mut b = [0u8; size_of::<usize>()];
    r.read_exact(&mut b)?;
    Ok(usize::from_ne_bytes(b))
}

pub fn write_usize<W: Write>(w: &mut W, v: usize) -> io::Result<()> {
    w.write_all(&v.to_ne_bytes())
}

/// Reads a length-prefixed string of at most `max_len` bytes. A longer length
/// is rejected before anything is allocated (the C code had a heap overflow
/// here before the 2026-12 audit).
pub fn read_string<R: Read>(r: &mut R, max_len: usize) -> io::Result<String> {
    let len = read_usize(r)?;
    if len > max_len {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            format!("string too long ({len} > {max_len})"),
        ));
    }

    let mut buf = vec![0u8; len];
    r.read_exact(&mut buf)?;

    String::from_utf8(buf).map_err(|e| io::Error::new(io::ErrorKind::InvalidData, e))
}

pub fn write_string<W: Write>(w: &mut W, s: &str) -> io::Result<()> {
    write_usize(w, s.len())?;
    w.write_all(s.as_bytes())
}

/// Sends `fd` over the unix socket `sock` (one dummy byte + `SCM_RIGHTS`).
pub fn send_fd<S: AsRawFd>(sock: &S, fd: RawFd) -> io::Result<()> {
    let mut byte = [0u8; 1];
    let mut iov = libc::iovec {
        iov_base: byte.as_mut_ptr().cast(),
        iov_len: byte.len(),
    };

    let space = unsafe { libc::CMSG_SPACE(size_of::<RawFd>() as u32) } as usize;
    let mut cbuf = vec![0u8; space];

    let mut msg: libc::msghdr = unsafe { std::mem::zeroed() };
    msg.msg_iov = &mut iov;
    msg.msg_iovlen = 1;
    msg.msg_control = cbuf.as_mut_ptr().cast();
    msg.msg_controllen = space as _;

    unsafe {
        let cmsg = libc::CMSG_FIRSTHDR(&msg);
        (*cmsg).cmsg_level = libc::SOL_SOCKET;
        (*cmsg).cmsg_type = libc::SCM_RIGHTS;
        (*cmsg).cmsg_len = libc::CMSG_LEN(size_of::<RawFd>() as u32) as _;
        std::ptr::copy_nonoverlapping(
            (&fd as *const RawFd).cast::<u8>(),
            libc::CMSG_DATA(cmsg),
            size_of::<RawFd>(),
        );
    }

    loop {
        let ret = unsafe { libc::sendmsg(sock.as_raw_fd(), &msg, libc::MSG_NOSIGNAL) };
        if ret == 1 {
            return Ok(());
        }
        if ret == -1 {
            let err = io::Error::last_os_error();
            if err.kind() == io::ErrorKind::Interrupted {
                continue;
            }
            return Err(err);
        }
        return Err(io::Error::new(io::ErrorKind::WriteZero, "short sendmsg"));
    }
}

/// Receives one fd from the unix socket `sock`. The fd is close-on-exec, and a
/// truncated control message is an error (it would leak or lose fds).
pub fn recv_fd<S: AsRawFd>(sock: &S) -> io::Result<OwnedFd> {
    let mut byte = [0u8; 1];
    let mut iov = libc::iovec {
        iov_base: byte.as_mut_ptr().cast(),
        iov_len: byte.len(),
    };

    let space = unsafe { libc::CMSG_SPACE(size_of::<RawFd>() as u32) } as usize;
    let mut cbuf = vec![0u8; space];

    let mut msg: libc::msghdr = unsafe { std::mem::zeroed() };
    msg.msg_iov = &mut iov;
    msg.msg_iovlen = 1;
    msg.msg_control = cbuf.as_mut_ptr().cast();
    msg.msg_controllen = space as _;

    let ret = loop {
        let ret = unsafe { libc::recvmsg(sock.as_raw_fd(), &mut msg, libc::MSG_CMSG_CLOEXEC) };
        if ret == -1 && io::Error::last_os_error().kind() == io::ErrorKind::Interrupted {
            continue;
        }
        break ret;
    };

    if ret == -1 {
        return Err(io::Error::last_os_error());
    }

    let mut received: Option<OwnedFd> = None;
    unsafe {
        let mut cmsg = libc::CMSG_FIRSTHDR(&msg);
        while !cmsg.is_null() {
            if (*cmsg).cmsg_level == libc::SOL_SOCKET && (*cmsg).cmsg_type == libc::SCM_RIGHTS {
                let data = libc::CMSG_DATA(cmsg);
                let payload = (*cmsg).cmsg_len as usize - (data as usize - cmsg as usize);
                let count = payload / size_of::<RawFd>();
                for i in 0..count {
                    let mut fd: RawFd = -1;
                    std::ptr::copy_nonoverlapping(
                        data.add(i * size_of::<RawFd>()),
                        (&mut fd as *mut RawFd).cast::<u8>(),
                        size_of::<RawFd>(),
                    );
                    let owned = OwnedFd::from_raw_fd(fd);
                    // INFO: keep the first fd; any extra ones are closed on drop.
                    if received.is_none() {
                        received = Some(owned);
                    }
                }
            }
            cmsg = libc::CMSG_NXTHDR(&msg, cmsg);
        }
    }

    if msg.msg_flags & libc::MSG_CTRUNC != 0 {
        return Err(io::Error::new(
            io::ErrorKind::InvalidData,
            "control message truncated",
        ));
    }

    if ret == 0 {
        return Err(io::Error::new(io::ErrorKind::UnexpectedEof, "peer closed"));
    }

    received.ok_or_else(|| io::Error::new(io::ErrorKind::InvalidData, "no fd in ancillary data"))
}
