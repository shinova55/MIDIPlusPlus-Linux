# Troubleshooting

**Sober is not focused.** COSMIC must advertise zcosmic_toplevel_info_v1 and report an activated surface with app ID org.vinegarhq.Sober. Select Play before returning to the piano or use the compositor binding from inside Sober. Detection is asynchronous. Virtual keys are routed at the seat level and a focus switch can race input delivery.

**Focus detection unavailable.** The Sober-only guard blocks playback. On other compositors configure and test the panic command, explicitly clear Sober only and focus the destination during the countdown. Manual mode sends to whichever application has keyboard focus. Auto-next is limited to guarded playback.

**No global F4.** Configure a custom keyboard shortcut in the desktop settings with the full path to the installed MIDI++ executable followed by --control panic. Verify the binding while the piano is focused. In-window F1 through F4 work locally. Portal GlobalShortcuts was absent on the tested COSMIC session.

**Permission denied.** Use the device ACL procedure in BUILD.md. Installing an AppImage or Debian package grants no access by itself. A write error destroys the virtual device. Check ~/.local/state/midiplusplus/logs/player.log for diagnostics.

**No live MIDI devices.** Connect a MIDI device, select Refresh, choose its readable ALSA source and enable input. Stop all keys disconnects the source. File playback can run without ALSA hardware.

**Missed dense notes.** Inspect the timing benchmark and reduce playback speed. Internal dispatch, compositor delivery and the game frame loop run on different clocks. A fast parser alone cannot establish the maximum usable in-game note rate.

**AppImage startup.** The build targets the Pop!_OS 26.04 glibc and graphics ABI. If FUSE is unavailable use --appimage-extract and start squashfs-root/AppRun. Older distributions may require rebuilding from source.

**IPC cannot connect after an upgrade.** Quit the previous instance and start the updated GUI under the same desktop account. Run the same executable with `--control status` from that session. The per-session socket uses XDG_RUNTIME_DIR. If a compositor binding points to a versioned AppImage filename, update the binding.

**Check the installed artifact.** Verify SHA256SUMS from the complete release directory. Use `dpkg-query -W midiplusplus-linux` to check the installed Debian version. The GUI title includes the Linux release identifier.
