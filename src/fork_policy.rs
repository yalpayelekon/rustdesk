use base::config::keys;

/// Capabilities outside the initial Windows desktop product are denied here,
/// even when an older profile or a remote account policy still enables them.
pub(crate) fn is_disabled_windows_capability(option: &str) -> bool {
    cfg!(target_os = "windows")
        && matches!(
            option,
            keys::OPTION_ENABLE_REMOTE_PRINTER
                | keys::OPTION_ENABLE_AUDIO
                | keys::OPTION_ENABLE_CAMERA
                | keys::OPTION_ENABLE_TERMINAL
                | keys::OPTION_ENABLE_TUNNEL
                | keys::OPTION_ENABLE_RECORD_SESSION
                | keys::OPTION_ENABLE_BLOCK_INPUT
                | keys::OPTION_ENABLE_PRIVACY_MODE
                | keys::OPTION_ALLOW_REMOTE_CONFIG_MODIFICATION
        )
}

pub(crate) fn is_disabled_windows_permission(name: &str) -> bool {
    cfg!(target_os = "windows")
        && matches!(
            name,
            "audio"
                | "remote_printer"
                | "camera"
                | "terminal"
                | "tunnel"
                | "recording"
                | "block_input"
                | "privacy_mode"
        )
}

pub(crate) fn official_updates_disabled() -> bool {
    cfg!(target_os = "windows")
}
