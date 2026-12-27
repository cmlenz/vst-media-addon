# VST MediaAddOn for BeOS

VST MediaAddOn lets BeOS applications use native VST 2 plug-ins as Media Kit nodes. In [Cortex](https://github.com/HaikuArchives/Cortex), for example, you could connect an audio input to an effect, adjust its parameters, and route the result to your speakers.

This is the **0.5.0dev** source tree from 1999–2001, preserved in Subversion in 2008. The [project page](https://cmlenz.net/projects/vst-addon/) has screenshots of the add-on in use. The [original manual](https://cmlenz.net/projects/vst-addon/docs/) describes the earlier 0.4.0 release.

## How it works

- [VSTAddOn.cpp](src/Media/VSTAddOn.cpp) discovers plug-ins and publishes each one as a Media Kit flavor. The default plug-in directory is `/boot/home/config/add-ons/media/vstplugins`.
- [VSTPlugin.cpp](src/General/VSTPlugin.cpp) wraps a plug-in instance. [AudioMaster.cpp](src/General/AudioMaster.cpp) handles callbacks from the plug-in to the host.
- [VSTFilterNode.cpp](src/Media/VSTFilterNode.cpp) processes incoming audio. [VSTProducerNode.cpp](src/Media/VSTProducerNode.cpp) and [VSTMidiConsumer.cpp](src/Midi/VSTMidiConsumer.cpp) cover instruments and MIDI input.
- [Editor](src/Editor) provides the parameter controls. The [preferences application](src/Preferences/PreferencesApp.cpp) shares the add-on binary and manages plug-in settings.

## Historical build

The original target was 32-bit x86 BeOS. The BeIDE release project compiled all 27 C++ files under [src](src), searched the six source subdirectories for headers, and linked against `be`, `media`, `midi2`, `root`, `tracker`, and `translation`. The add-on entry point is `make_media_addon`.

The source expects the original VST 2.0 SDK headers `AEffect.h` and `aeffectx.h` on an external include path. It requires plug-ins compiled for BeOS. This repository contains historical source only. It has no build system or tested Haiku port.

## Publication notes

This edition omits the VST SDK, VSTGUI, SDK documentation and comments, BeIDE project files, binary resources, and unused files outside the release build. The About window uses text in place of its original logo resource.

Christopher Lenz's code is available under the [MIT License](LICENSE). See [third-party notices](NOTICES.md) for the Be and Cortex terms. See [Steinberg's VST 2 FAQ](https://github.com/steinbergmedia/vst3_dev_portal/blob/main/src/pages/FAQ/Licensing.md#L63-L71) for the separate terms covering SDK files and binary distribution.

VST is a trademark of Steinberg Media Technologies GmbH.
