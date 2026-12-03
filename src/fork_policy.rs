use base::config::keys;
use std::collections::HashMap;

#[cfg(windows)]
pub(crate) const WINDOWS_PRODUCT_NAME: &str = "RustDeskLite";

#[cfg(windows)]
pub(crate) fn initialize_windows_identity() {
    static INIT: std::sync::Once = std::sync::Once::new();
    INIT.call_once(|| {
        *hbb_common::config::APP_NAME.write().unwrap() = WINDOWS_PRODUCT_NAME.to_owned();
    });
}

#[cfg(windows)]
pub(crate) fn seed_windows_device_id() {
    use hbb_common::config::Config;

    if !std::env::args_os().nth(1).is_some_and(|arg| arg == "--import-config")
        && matches!(Config::file().try_exists(), Ok(false))
    {
        // The desktop default uses the MAC address. A fresh fork profile must
        // start with a different ID when stock RustDesk runs on the same host.
        Config::update_id();
    }
}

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
                | keys::OPTION_ALLOW_AUTO_RECORD_INCOMING
                | keys::OPTION_ALLOW_AUTO_RECORD_OUTGOING
                | keys::OPTION_ALLOW_REMOVE_WALLPAPER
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

pub(crate) fn strip_disabled_windows_capabilities(options: &mut HashMap<String, String>) {
    options.retain(|key, _| !is_disabled_windows_capability(key));
}

pub(crate) fn enforce_disabled_windows_options(options: &mut HashMap<String, String>) {
    for (key, value) in options.iter_mut() {
        if is_disabled_windows_capability(key) {
            *value = "N".to_owned();
        }
    }
}

pub(crate) fn official_updates_disabled() -> bool {
    cfg!(target_os = "windows")
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn windows_policy_denies_out_of_scope_capabilities_and_preserves_essentials() {
        let disabled = [
            keys::OPTION_ENABLE_REMOTE_PRINTER,
            keys::OPTION_ENABLE_AUDIO,
            keys::OPTION_ENABLE_CAMERA,
            keys::OPTION_ENABLE_TERMINAL,
            keys::OPTION_ENABLE_TUNNEL,
            keys::OPTION_ENABLE_RECORD_SESSION,
            keys::OPTION_ALLOW_AUTO_RECORD_INCOMING,
            keys::OPTION_ALLOW_AUTO_RECORD_OUTGOING,
            keys::OPTION_ALLOW_REMOVE_WALLPAPER,
            keys::OPTION_ENABLE_BLOCK_INPUT,
            keys::OPTION_ENABLE_PRIVACY_MODE,
            keys::OPTION_ALLOW_REMOTE_CONFIG_MODIFICATION,
        ];
        for key in disabled {
            assert_eq!(
                is_disabled_windows_capability(key),
                cfg!(target_os = "windows"),
                "unexpected policy for {key}"
            );
        }

        let retained = [
            keys::OPTION_ENABLE_KEYBOARD,
            keys::OPTION_ENABLE_CLIPBOARD,
            keys::OPTION_ENABLE_FILE_TRANSFER,
            keys::OPTION_ENABLE_REMOTE_RESTART,
            keys::OPTION_APPROVE_MODE,
            keys::OPTION_VERIFICATION_METHOD,
        ];
        for key in retained {
            assert!(
                !is_disabled_windows_capability(key),
                "essential option {key} must remain allowed"
            );
        }
    }

    #[test]
    fn windows_policy_denies_disabled_permissions_and_preserves_essentials() {
        for perm in [
            "audio",
            "remote_printer",
            "camera",
            "terminal",
            "tunnel",
            "recording",
            "block_input",
            "privacy_mode",
        ] {
            assert_eq!(
                is_disabled_windows_permission(perm),
                cfg!(target_os = "windows"),
                "unexpected permission policy for {perm}"
            );
        }
        for perm in ["keyboard", "clipboard", "file", "restart"] {
            assert!(
                !is_disabled_windows_permission(perm),
                "essential permission {perm} must remain allowed"
            );
        }
    }

    #[test]
    fn windows_policy_strips_and_enforces_options_maps() {
        let mut opts = HashMap::from([
            (keys::OPTION_ENABLE_KEYBOARD.to_owned(), "Y".to_owned()),
            (keys::OPTION_ENABLE_FILE_TRANSFER.to_owned(), "Y".to_owned()),
            (keys::OPTION_ENABLE_AUDIO.to_owned(), "Y".to_owned()),
            (keys::OPTION_ENABLE_PRIVACY_MODE.to_owned(), "Y".to_owned()),
            (keys::OPTION_ALLOW_AUTO_RECORD_INCOMING.to_owned(), "Y".to_owned()),
        ]);

        let mut enforced = opts.clone();
        enforce_disabled_windows_options(&mut enforced);
        assert_eq!(enforced.get(keys::OPTION_ENABLE_KEYBOARD).map(String::as_str), Some("Y"));
        assert_eq!(enforced.get(keys::OPTION_ENABLE_FILE_TRANSFER).map(String::as_str), Some("Y"));
        if cfg!(target_os = "windows") {
            assert_eq!(enforced.get(keys::OPTION_ENABLE_AUDIO).map(String::as_str), Some("N"));
            assert_eq!(enforced.get(keys::OPTION_ENABLE_PRIVACY_MODE).map(String::as_str), Some("N"));
            assert_eq!(enforced.get(keys::OPTION_ALLOW_AUTO_RECORD_INCOMING).map(String::as_str), Some("N"));
        }

        strip_disabled_windows_capabilities(&mut opts);
        assert!(opts.contains_key(keys::OPTION_ENABLE_KEYBOARD));
        assert!(opts.contains_key(keys::OPTION_ENABLE_FILE_TRANSFER));
        if cfg!(target_os = "windows") {
            assert!(!opts.contains_key(keys::OPTION_ENABLE_AUDIO));
            assert!(!opts.contains_key(keys::OPTION_ENABLE_PRIVACY_MODE));
            assert!(!opts.contains_key(keys::OPTION_ALLOW_AUTO_RECORD_INCOMING));
        }
    }

    #[test]
    fn windows_policy_blocks_official_updates() {
        assert_eq!(official_updates_disabled(), cfg!(target_os = "windows"));
    }
}
