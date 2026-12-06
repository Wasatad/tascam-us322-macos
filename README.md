# TASCAM US-322 on macOS

This small helper enables the US-322 using the USB audio driver built into macOS. It requires no kernel extension, firmware update, administrator privileges or changes to System Integrity Protection.

**Tested on one Mac mini M4 running macOS 27.2.1.** Headphone playback, stereo line output, electric guitar input and one USB reconnect worked at a device rate of 44.1 kHz. Other Macs, sleep and wake, reboot, higher sample rates, DSP controls and full channel mapping still need testing.

## Quick start

Connect one US-322. Turn down PHONES and LINE OUT before testing. You need Apple's Command Line Tools. If necessary, run `xcode-select --install` and finish installation first.

```sh
git clone https://github.com/Wasatad/tascam-us322-macos.git
cd tascam-us322-macos
mkdir -p build
clang -Wall probe.c -framework IOKit -framework CoreFoundation -o build/probe
./build/probe --uac2
```

Select **US-322** in **System Settings → Sound → Output**. Check the default input too, as macOS may switch it automatically. Start at 44.1 kHz in Audio MIDI Setup. Turn MON MIX toward the computer and gradually raise the appropriate output level.

## Automatic reconnection (optional)

From the same folder, after building the helper, run

```sh
bash agent.sh install
```

This uses Python 3 to register a per-user LaunchAgent named `local.tascam.us322.uac2`. It copies the executable into your user Library and checks at login and every 10 seconds. Allow a few seconds for the device to appear after reconnecting.

To remove the agent and its installed copy, run

```sh
bash agent.sh uninstall
```

Unplug and reconnect the interface to clear the temporary configuration. Without the agent, repeat `./build/probe --uac2` after reconnecting.

## How it works

The tested device (`0644:8040`, bcdDevice `0200`) started unconfigured. Configuration 1 uses vendor-specific interfaces. Configuration 2 exposes a USB Audio Class 2.0 function. The helper checks the expected descriptors and selects configuration 2 through IOKit. Apple's usbaudiod then publishes the device in Core Audio, which reported four output and six input channels.

Run `./build/probe` without arguments for a read-only descriptor dump. Compare it with [the test unit's descriptors](descriptors.txt). The helper handles only the first matching unit and leaves configuration 2 alone if already active. If configuration 1 is active, close any competing driver and reconnect the interface. Avoid running another driver targeting this device at the same time.

## Community testing

Please [open an issue](https://github.com/Wasatad/tascam-us322-macos/issues) with your Mac model, macOS version, configuration number, sample rate and observed behavior. Remove personal identifiers from logs before posting.

Background and discussion: [Ozzy issue #91](https://github.com/mischa85/Ozzy/issues/91). This independent community project does not require Ozzy and is not affiliated with TASCAM.
