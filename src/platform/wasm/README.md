# mGBA-wasm

This package is a bundled version of my [mGBA fork](https://github.com/thenick775/mgba/tree/feature/wasm) compiled to webassembly.

This core is framework agnostic, and can be instantiated in any framework, including vanilla javascript.

See the [api documentation](https://thenick775.github.io/mgba/) for in depth details.

This core currently powers [gbajs3](https://gba.nicholas-vancise.dev)!

## Install

```bash
npm i @thenick775/mgba-wasm
```

## React

To instantiate the emulator using react:

```
import mGBA, { type mGBAEmulator } from '@thenick775/mgba-wasm';
import { useEffect, useState } from 'react';

export const useEmulator = (canvas: HTMLCanvasElement | null) => {
  const [emulator, setEmulator] = useState<mGBAEmulator | null>(null);

  useEffect(() => {
    const initialize = async () => {
      if (canvas) {
        const Module = await mGBA({ canvas });

        const mGBAVersion =
          Module.version.projectName + ' ' + Module.version.projectVersion;
        console.log(mGBAVersion);

        await Module.FSInit();

        setEmulator(Module);
      }
    };

    initialize();
  }, [canvas]);

  return emulator;
};
```

## Vanilla

In a vanilla javascript project with no bundler, first download the published package tarball:

```bash
npm pack @thenick775/mgba-wasm
```

Extract these files from `package/dist/` and serve them from the same origin as your page:

- `mgba.js`
- `mgba.wasm`
- `mgba.data`
- `mgba.wrapper.js`

Then instantiate the emulator as follows:

```html
<canvas id="canvas" width="240" height="160"></canvas>

<script type="module">
  import mGBA from "./mgba.wrapper.js";

  const canvas = document.getElementById("canvas");
  const Module = await mGBA({ canvas });
  await Module.FSInit();

  console.log(
    `version ${Module.version.projectName + " " + Module.version.projectVersion}`,
  );
</script>
```

## Cross-origin Isolation

This core uses threads, so the page serving these files must enable cross-origin isolation:

```
Cross-Origin-Opener-Policy: same-origin
Cross-Origin-Embedder-Policy: require-corp
```

All four files must be same-origin with the page because the threaded runtime starts its pthread worker from `mgba.js`.

## API

The core exposes the following contract in addition to some standard Emscripten `Module` utilities such as `Module.FS`. This is a stateful emulator runtime designed to be created once, retained by the host application, and driven through the imperative API below.

Lifecycle:

- `FSInit()`
- `FSSync()`
- `pauseGame()`
- `resumeGame()`
- `pauseAudio()`
- `resumeAudio()`
- `quickReload()`
- `quitGame()`
- `quitMgba()`

ROM and file management:

- `loadGame(romPath, savePathOverride)`
- `listRoms()`
- `listSaves()`
- `filePaths()`
- `uploadRom(file, callback)`
- `uploadSaveOrSaveState(file, callback)`
- `uploadCheats(file, callback)`
- `uploadPatch(file, callback)`
- `uploadScreenshot(file, callback)`
- `uploadAutoSaveState(autoSaveStateName, data)`

Input management:

- `bindKey(bindingName, inputName)`
- `buttonPress(name)`
- `buttonUnpress(name)`
- `toggleInput(enabled)`

Save data and save states:

- `getSave()`
- `saveState(slot)`
- `loadState(slot)`
- `saveStateSlot(slot, flags)`
- `loadStateSlot(slot, flags)`
- `forceAutoSaveState()`
- `loadAutoSaveState()`
- `getAutoSaveState()`

Audio, timing, and speed:

- `getVolume()`
- `setVolume(percent)`
- `getMainLoopTimingMode()`
- `getMainLoopTimingValue()`
- `setMainLoopTiming(mode, value)`
- `getFastForwardMultiplier()`
- `setFastForwardMultiplier(multiplier)`
  - Set `fastForwardPreservePitch: true` in the core settings to keep the pitch of game audio during fast-forward (up to 20×). Tempo follows the game. The default is off. The WASM audio output uses [Sonic](https://github.com/waywardgeek/sonic/tree/b93885dcb70aae50c6f76b0fe4e0868f029a077e) under the [Apache 2.0 license](../../third-party/sonic/LICENSE).
- `screenshot(fileName)`

Callbacks and core settings:

- `addCoreCallbacks(coreCallbacks)`
- `autoLoadCheats()`
- `setLogger(callback)`
- `setCoreSettings(coreSettings)`
- `toggleRewind(toggle)`

Local link cable play:

- `linkLocalStartSession(options)`
- `linkLocalStopSession()`
- `linkLocalSetActivePlayer(player)`
- `linkLocalGetStatus()`

Video shaders:

- `listShaders()`
- `loadShader(shaderPath)`
- `unloadShader()`

See `dist/mgba.d.ts` for full signatures and inline documentation.

## Source

See the repo [README](https://github.com/thenick775/mgba/tree/feature/wasm#readme) for further details such as:

- building from source
- running the bundled demo
- repository and implementation details

## Single-player GBA cartridge peripherals

After `loadGame` succeeds, check `gbaPeripherals` for the cartridge's
`solar`, `tilt`, `gyro` and `rumble` flags. Use `setSolarLevel(0..10)` for the
desktop solar scale. Call `setMotion(x, y, z)` with signed tilt on X and Y
and angular velocity around Z, all normalized to -1 through 1. Send zeros
when the input source stops. A new game starts at level 0 with no motion.

Set `onRumble` to receive the peak motor intensity (0 through 1) on the
browser thread. Renew a short effect for each positive update. Zero ends
the effect. The host owns controller selection and device permissions.
