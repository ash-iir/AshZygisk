//! ReZygisk daemon entry point (Rust port, work in progress).
//!
//! Only `version` is implemented. The shipped daemon is still the C one in
//! `zygiskd/`; this binary is built by CI but not packaged.

fn main() {
    let mut args = std::env::args().skip(1);
    match args.next().as_deref() {
        Some("version") => {
            println!("ReZygisk Daemon (Rust port) {}", env!("CARGO_PKG_VERSION"));
        }
        _ => {
            eprintln!("Usage: zygiskd [version]");
            std::process::exit(1);
        }
    }
}
