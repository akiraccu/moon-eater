# Moon-Eater

One sword duel on a moonlit lake, repeated until you win.

![The duel](pictures/screenshot-1.png)

## Play

1. Download **Moon-Eater-Windows.zip** from [Releases](../../releases).
2. Unzip the whole folder.
3. Open `Duel.exe`. The game is not signed, so Windows may warn you: choose **More info**, then **Run anyway**.

Windows only. Needs a graphics card that supports DirectX 12. The first start can stay black for up to a minute.

## Controls

| Action | Controller | Keyboard / mouse |
|---|---|---|
| Attack (hold for a thrust) | RB | Left click |
| Guard; tap just before impact to deflect | LB | Right click |
| Step; hold to sprint; step into a thrust for a Mikiri counter | B | Shift |
| Jump; again above him for a rebound kick | A | Space |
| Combat art | LB + RB | F, or guard + attack |
| Use tool / change tool | RT / Y | Ctrl / E |
| Drink from the gourd | X or D-pad up | R |
| Lock on | Right stick click | Q or middle click |
| Menu | Start | Esc |
| On death: die / resurrect | LB / RB | Left / right click |
| Skip the intro | Hold A | Hold Space |

## How the duel works

- **Deflect.** The window is 200 ms on a clean first press. Pressing again within half a second shrinks it to 133, 100, then 67 ms; pure mashing gets nothing. A deflect resets it.
- **Posture.** Deflecting can never break your posture, only blocking can. Yours recovers fastest with guard held and slower when you are hurt.
- **His posture.** It recovers quickly while he is healthy. Cut his health first, then keep up the pressure.
- **Red mark (危).** Cannot be blocked. A thrust: step into it (or deflect it). A sweep: jump, then jump again off him.
- **The sink.** He drops into the lake and only his reflection remains. Watch the water.
- **Second life.** After the eclipse, each heavy cut is followed by a burning echo of itself about half a second later. Deflect twice.
- **Resurrection.** You start with one and can earn it back by drawing blood or landing a deathblow.

## Open the project

You need Windows, [Unreal Engine 5.9](https://www.unrealengine.com/download) with **Templates and Feature Packs** ticked, and Visual Studio 2022 with the C++ game tools.

1. Download this repo: **Code > Download ZIP**, then unzip it to a short path such as `C:\Games\moon-eater`. Unreal has trouble with long paths.
2. Run `Get Unreal files.bat` once. It makes the walking and jogging clips from the mannequin in your own Unreal. Without them the fighters cannot walk.
3. Open `Duel/Duel.uproject` and answer **Yes** when Unreal asks to build it.
4. Press Play.

| Folder | What is in it |
|---|---|
| `Duel` | The Unreal project: C++ in `Duel/Source/Duel`, assets in `Duel/Content/Duel` |
| `art` | The scripts that made the models, animation, textures, music and sound. They are here to read. To run them, map this folder to drive K: (`subst K: "<this folder>"`), set `UE_ROOT` to your Unreal folder, and run `art/ue/export_manny.py`, `art/bl/manny_import.py` and `art/ue/export_loco.py` first |
| `setup` | What `Get Unreal files.bat` runs |

## Credits

I made this game with AI, using Unreal Engine. The two fighters are built on the body and skeleton of Epic Games' Unreal mannequin, and they walk with its animations. Those parts are covered by the [Unreal Engine licence](https://www.unrealengine.com/eula/unreal), so use them only with Unreal Engine.
