//! Protocol constants shared with the loader (`zygiskd/src/constants.h`).
//! Values must never change: the loader inside a running zygote may be older
//! than the daemon after a hot install.

/// First byte a client sends on the daemon socket.
#[repr(u8)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Action {
    ZygoteInjected = 0,
    GetProcessFlags = 1,
    GetInfo = 2,
    ReadModules = 3,
    RequestCompanionSocket = 4,
    GetModuleDir = 5,
    ZygoteRestart = 6,
    UpdateMountNamespace = 7,
    RemoveModule = 8,
}

impl TryFrom<u8> for Action {
    type Error = u8;

    fn try_from(v: u8) -> Result<Self, u8> {
        Ok(match v {
            0 => Action::ZygoteInjected,
            1 => Action::GetProcessFlags,
            2 => Action::GetInfo,
            3 => Action::ReadModules,
            4 => Action::RequestCompanionSocket,
            5 => Action::GetModuleDir,
            6 => Action::ZygoteRestart,
            7 => Action::UpdateMountNamespace,
            8 => Action::RemoveModule,
            other => return Err(other),
        })
    }
}

/// Bits of the `GetProcessFlags` / `GetInfo` answer.
pub mod flags {
    pub const GRANTED_ROOT: u32 = 1 << 0;
    pub const ON_DENYLIST: u32 = 1 << 1;
    pub const CLEAN_MNS: u32 = 1 << 26;
    pub const IS_MANAGER: u32 = 1 << 27;
    pub const ROOT_IS_APATCH: u32 = 1 << 28;
    pub const ROOT_IS_KSU: u32 = 1 << 29;
    pub const ROOT_IS_MAGISK: u32 = 1 << 30;
    pub const IS_FIRST_STARTED: u32 = 1 << 31;
}

/// `UpdateMountNamespace` state byte.
#[repr(u8)]
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum MountNamespaceState {
    Clean = 0,
    Mounted = 1,
}

impl TryFrom<u8> for MountNamespaceState {
    type Error = u8;

    fn try_from(v: u8) -> Result<Self, u8> {
        match v {
            0 => Ok(Self::Clean),
            1 => Ok(Self::Mounted),
            other => Err(other),
        }
    }
}

/// Datagram commands sent to the monitor's controller socket (`LP_SELECT(a, b)`:
/// `a` for 32-bit, `b` for 64-bit daemons).
pub mod controller {
    #[cfg(target_pointer_width = "64")]
    pub const ZYGOTE_INJECTED: u32 = 4;
    #[cfg(target_pointer_width = "32")]
    pub const ZYGOTE_INJECTED: u32 = 5;

    #[cfg(target_pointer_width = "64")]
    pub const DAEMON_SET_INFO: u32 = 6;
    #[cfg(target_pointer_width = "32")]
    pub const DAEMON_SET_INFO: u32 = 7;

    #[cfg(target_pointer_width = "64")]
    pub const DAEMON_SET_ERROR_INFO: u32 = 8;
    #[cfg(target_pointer_width = "32")]
    pub const DAEMON_SET_ERROR_INFO: u32 = 9;
}

/// Process names longer than this are rejected (`PROCESS_NAME_MAX_LEN` - 1).
pub const PROCESS_NAME_MAX_LEN: usize = 256;

/// Module library architecture directory name, as the loader expects it.
pub const ARCH_STR: &str = if cfg!(target_arch = "aarch64") {
    "arm64-v8a"
} else if cfg!(target_arch = "arm") {
    "armeabi-v7a"
} else if cfg!(target_arch = "x86_64") {
    "x86_64"
} else if cfg!(target_arch = "x86") {
    "x86"
} else {
    "unknown"
};
