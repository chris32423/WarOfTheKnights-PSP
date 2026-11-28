WAR OF THE KNIGHTS - PSP UPGRADE PROTOTYPE

This is an experimental 2D PSP homebrew prototype with:
- Player movement (D-pad)
- Sword attack (X)
- Run (R trigger)
- Five chasing enemies with simple health
- Player health and defeat/restart
- A castle backdrop and a capture flag objective

CONTROLS
D-pad: Move
X: Sword attack
R trigger: Run
START: Restart after defeat

BUILD
Requires PSPDEV / PSPSDK.
Run `make` in this directory. The output should be EBOOT.PBP.

INSTALL
Copy EBOOT.PBP to:
PSP/GAME/WarOfTheKnights/EBOOT.PBP

NOTE
This is a new prototype upgrade, not a full port of the original browser game.
It has not been tested on hardware in this environment. If the build fails,
share the GitHub Actions error log so the build can be corrected.
