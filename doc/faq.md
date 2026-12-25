# Frequently Asked Questions

English | [Русский](./faq.rus.md)

List of frequently asked questions

## Questions and Answers

### What is Ultimate X-Ray and Ultimate X-Ray Team? Who are you?

Ultimate X-Ray is a fork of IX-Ray Engine, focused on providing more stable foundation for modmakers. For more details, see the project description.

### В чём была проблема развивать уже существующий IX-Ray Engine?

For a long time this was the case. As time passed, misunderstanding began to occur. There were so many of them, that it was easier to fork repository than do something in the previous one.

### Which version of Windows is required to run Ultimate X-Ray?

Minimum version required is Windows 7 x64 SP1, recomended versions - Windows 10/11.

### What renders and types of lighting are available?

All original renders are available. DirectX 10 works on a backward compatibility scheme with DirectX 11. The choice of DirectX 9 render has been simplified: now instead of 3 presets, 1 is available with __full__ functionality preservation of the previous ones.

### What is the status of Direct 9 render support?

At the moment, DirectX 9 is still supported by the project, but in the future, new features will not be added to the DirectX 9 render.

### Why is fullscreen mode not working on Debug/Mixed config of the engine?

This is done intentionally to solve engine debugging problems (minimizing, etc) and since these builds are not intended for players

### What is Nvidia DLSS and AMD FSR3 in the context of this project?

Both technologies take an image with a lower resolution and scale it up to a higher resolution. They use advanced algorithms to make this scaling higher quality. DLSS uses artificial intelligence and deep learning to predict and improve image details, while FSR uses noise reduction and edge smoothing algorithms to achieve a similar result. As a result, these technologies provide a sharper and smoother image, improving graphics quality and game performance even on less powerful systems. If these scaling methods are used in native mode, they will work as anti-aliasing

### What is the difference between the game (player) and developer builds?

The developer build includes a full set of in-game tools, including debug console commands and cheats, for testing purposes. These features are disabled in the player build, which provides a clean engine without additional tools. Only the engine differs; the game resources are the same in both versions. Modders are advised to start working with the developer build and replace the bin folder with the version from the player build before release

### Is multiplayer supported and is its development planned?

Unlike some other projects, we do not aim to completely bury the possibility of multiplayer gaming. We try our best to make multiplayer experience as stable and enjoyable as the singleplayer one.

### I found a bug, what should I do?

Fill out the [form](https://github.com/uxray-team/ultimate-xray/issues/new?assignees=&labels=bug&projects=&template=bug_report.yml) on GitHub.

### I have an idea and I think it might be useful to others. How can I report it?

Fill out the [form](https://github.com/uxray-team/ultimate-xray/issues/new?assignees=&labels=enhancement&projects=&template=feature_request.yml) on GitHub

### I want to move to your engine, but I need `feature_name`, what should I do?

Also fill out the corresponding [form](https://github.com/uxray-team/ultimate-xray/issues/new?assignees=&labels=enhancement&projects=&template=feature_request.yml)

### Do you plan to adapt the Anomaly mod?

We have no such plans. Anomaly adaptation is pointless because:

1) Many elements in Anomaly were moved Lua and cause freezes.
2) There's a very high chance of losing compatibility with community addons.

### How does your engine differ from others?

We offer a complete development platform: a game engine with built‑in tools, a full set of editors, utilities, plugins, and detailed documentation. Every serious project has its own documentation, releases, and descriptions - you can review and compare them to choose what suits you best. It is also important to independently verify the functionality of each platform you are interested in, rather than relying solely on stated features

### You have so many features! But where is the documentation?

It is available on the [wiki](https://uxray-team.github.io)

### There are multiple `gamedata` folders in your repository, why are they here?

Some engine fixes and changes require corresponding changes in game resources. Moreover, there were a huge number of problems not only in the engine but also in the game files that required fixes for the game to work correctly or to properly support mods. The repository contains full gamedata (without assets), and only the modified files are in the releases

### How can an ordinary player or modder help the project?

The best support is to help with testing and spreading information about the project. Create your modifications, builds, update old modifications, and let us know about it for publication on our resources

### Will only your tools (editors, utilities) or third-party ones be suitable for the engine?

We did not break backward compatibility with the original game formats, so we can talk about full backward compatibility. Both our and third-party tools will be suitable

### I launched DLSS/FSR and the image became too blurry or sharp. How to fix this?

There is a "Sharpness" slider in the graphics settings. Adjust it to a comfortable value
