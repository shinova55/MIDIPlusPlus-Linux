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

**Missing libraries or no window.** Run the executable from a terminal in your graphical session. For the DEB, inspect `dpkg-deb -f ./midiplusplus-linux_1.0.6+linux.2-1_amd64.deb Depends` and try APT's simulated install. For a trusted extracted AppImage, inspect the terminal error from `./squashfs-root/AppRun`. A missing or incompatible host library can require a source build. An XDG runtime directory must belong to the logged-in user and be inaccessible to other users.

**The song advances but the piano is silent.** Check `midiplusplus --capabilities`, match the 61/88-key layout and verify the focused destination. A letter-key piano needs Keys output. A MidiConnect piano needs its matching receiver enabled and a working keypad mapping. Return to the intended piano after changing settings. Check `midiplusplus --control status` for submitted key edges, write failures and MidiConnect batch drops.

**Notes remain held after a window switch.** Return to the same piano, keep it focused and invoke the global panic shortcut. This lets MidiConnect flush receiver releases deferred during focus loss. After a crash or device failure, use the receiver's reset if necessary.

**Playback pauses when another window opens.** This is the expected behavior of the Sober-only guard. Refocus the piano and use the play-pause shortcut. A desktop without the COSMIC protocol needs explicit manual focus mode.

**Live source is missing.** Run `aconnect -i` and `aseqdump -l` in the same session. Check the USB connection and whether the system exposes `/dev/snd/seq`. Once events appear in ALSA, choose Refresh, the matching source and channel, then Enable input.
