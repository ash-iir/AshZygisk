//! ReZygisk daemon, Rust port (work in progress).
//!
//! The port goes module by module behind the exact wire protocol of the C daemon
//! (`zygiskd/src`), so the in-zygote loader never sees a difference. Nothing here
//! is shipped in the module zip yet.

pub mod protocol;
pub mod wire;
