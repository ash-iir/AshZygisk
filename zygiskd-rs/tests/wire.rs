use std::io::{Read, Write};
use std::os::fd::AsRawFd;
use std::os::unix::net::UnixStream;

use zygiskd::protocol::{flags, Action, MountNamespaceState};
use zygiskd::wire::*;

#[test]
fn action_values_match_c() {
    for (byte, action) in [
        (0, Action::ZygoteInjected),
        (1, Action::GetProcessFlags),
        (2, Action::GetInfo),
        (3, Action::ReadModules),
        (4, Action::RequestCompanionSocket),
        (5, Action::GetModuleDir),
        (6, Action::ZygoteRestart),
        (7, Action::UpdateMountNamespace),
        (8, Action::RemoveModule),
    ] {
        assert_eq!(Action::try_from(byte), Ok(action));
        assert_eq!(action as u8, byte);
    }
    assert_eq!(Action::try_from(9), Err(9));
    assert_eq!(MountNamespaceState::try_from(2), Err(2));
}

#[test]
fn flag_bits_match_c() {
    assert_eq!(flags::GRANTED_ROOT, 0x1);
    assert_eq!(flags::ON_DENYLIST, 0x2);
    assert_eq!(flags::CLEAN_MNS, 0x0400_0000);
    assert_eq!(flags::IS_MANAGER, 0x0800_0000);
    assert_eq!(flags::ROOT_IS_APATCH, 0x1000_0000);
    assert_eq!(flags::ROOT_IS_KSU, 0x2000_0000);
    assert_eq!(flags::ROOT_IS_MAGISK, 0x4000_0000);
    assert_eq!(flags::IS_FIRST_STARTED, 0x8000_0000);
}

#[test]
fn integers_are_native_width_and_endian() {
    let mut buf = Vec::new();
    write_u8(&mut buf, 7).unwrap();
    write_u32(&mut buf, 0xA1B2C3D4).unwrap();
    write_usize(&mut buf, 42).unwrap();

    let mut expected = vec![7u8];
    expected.extend_from_slice(&0xA1B2C3D4u32.to_ne_bytes());
    expected.extend_from_slice(&42usize.to_ne_bytes());
    assert_eq!(buf, expected);

    let mut r = &buf[..];
    assert_eq!(read_u8(&mut r).unwrap(), 7);
    assert_eq!(read_u32(&mut r).unwrap(), 0xA1B2C3D4);
    assert_eq!(read_usize(&mut r).unwrap(), 42);
}

#[test]
fn string_layout_matches_c() {
    let mut buf = Vec::new();
    write_string(&mut buf, "com.android.systemui").unwrap();
    assert_eq!(&buf[..std::mem::size_of::<usize>()], &20usize.to_ne_bytes());
    assert_eq!(
        &buf[std::mem::size_of::<usize>()..],
        b"com.android.systemui"
    );

    let mut r = &buf[..];
    assert_eq!(read_string(&mut r, 256).unwrap(), "com.android.systemui");
}

#[test]
fn oversized_string_is_rejected_before_allocation() {
    let mut buf = Vec::new();
    write_usize(&mut buf, usize::MAX).unwrap();
    let mut r = &buf[..];
    assert!(read_string(&mut r, 256).is_err());

    let mut buf = Vec::new();
    write_usize(&mut buf, 257).unwrap();
    buf.extend(std::iter::repeat(b'a').take(257));
    let mut r = &buf[..];
    assert!(read_string(&mut r, 256).is_err());
}

#[test]
fn short_reads_are_errors() {
    let mut r: &[u8] = &[1, 2];
    assert!(read_u32(&mut r).is_err());

    let mut buf = Vec::new();
    write_usize(&mut buf, 10).unwrap();
    buf.extend_from_slice(b"abc");
    let mut r = &buf[..];
    assert!(read_string(&mut r, 256).is_err());
}

#[test]
fn fd_passing_roundtrip_and_cloexec() {
    let (a, b) = UnixStream::pair().unwrap();
    let (mut p1, mut p2) = UnixStream::pair().unwrap();

    send_fd(&a, p1.as_raw_fd()).unwrap();
    let got = recv_fd(&b).unwrap();

    let fdflags = unsafe { libc::fcntl(got.as_raw_fd(), libc::F_GETFD) };
    assert!(
        fdflags & libc::FD_CLOEXEC != 0,
        "received fd must be close-on-exec"
    );

    // INFO: the received fd is the same socket: writing through it reaches p2.
    let mut via = UnixStream::from(got);
    via.write_all(b"hi").unwrap();
    let mut out = [0u8; 2];
    p2.read_exact(&mut out).unwrap();
    assert_eq!(&out, b"hi");
    let _ = p1.flush();
}

#[test]
fn fd_then_data_does_not_swallow_following_bytes() {
    let (mut a, mut b) = UnixStream::pair().unwrap();
    let (p1, _p2) = UnixStream::pair().unwrap();

    send_fd(&a, p1.as_raw_fd()).unwrap();
    write_u32(&mut a, 0xDEADBEEF).unwrap();

    let _fd = recv_fd(&b).unwrap();
    assert_eq!(read_u32(&mut b).unwrap(), 0xDEADBEEF);
}

#[test]
fn recv_fd_without_fd_is_an_error() {
    let (mut a, b) = UnixStream::pair().unwrap();
    write_u8(&mut a, 0).unwrap();
    assert!(recv_fd(&b).is_err());
}
