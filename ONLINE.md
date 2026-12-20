# Online co-op for two players

## Handover between Codex and Claude

**Updated 2026-12-20 · Codex · phase 2 in progress**

- **Done** — Multiplayer → Online Coop shows Host Game and Join Game, disabled.
  The O key opens the page, Back, Escape and B return to Multiplayer.
  `AddCampaignPages` is in `OpenClaw/Engine/UserInterface/UserInterface.cpp`.
- **Done** — Phase 1. The real game takes input from a test process and returns numbered state.
- **In progress** — Phase 2. A second game instance as a client on the same PC.
- **Next step** — Connect Host Game and Join Game to the bridge. Send the map number in Draw, load the matching map after a complete frame and test the 1 → 2 transition without the client writing saves.
- **Who is working** — Codex, online/ and the online menu and transport in OpenClaw/Engine.
- **Blockers** — None for the next local test. An operator account will be needed only
  to deploy the internet service. No secrets in the documentation.
- **Last verified** — Local room expiry and WebRTC round trip passed. Previous tests — `test-online.ps1` passed (49.8 ms to a confirmed frame), `test-viewer.ps1` received 20 frames on the first map. `test-coop.ps1` passed locally on maps 1–11.

### How to pick up on a small token budget

1. Read this section, the line of the active phase and `git status --short`.
   Check the changes in the files involved. If the other agent is working on
   the same part, arrange a handover or carry on with independent work.
2. **After every working step, test, change of decision or blocker, and
   before interrupting work,** rewrite the status at the top and update the
   phase line. Release work you took over when handing it on. Do not wait
   for the end of a long session.
3. Add a short entry to the changelog. For work in progress also list the
   uncommitted changes in the working tree, the last error and the exact next
   step. Use "done" only once the criterion is verified. Commit every
   finished and verified step separately.

Changelog entry template:

`Date · agent · phase | result | files / commit | test and result | remaining / blocker`

## What the players will see

1. The host chooses **Host Game**. The game shows a one-time code, for example
   `K7M4-9X2P`, a **Copy Code** button and a waiting status.
2. The other player chooses **Join Game**, pastes the code with Ctrl+V or
   types it, and confirms with **Connect**. Accept lower and upper case,
   ignore spaces and dashes. The players exchange just one code.
3. Both see the connection status and the level choice. In the first version
   the host controls Claw and picks from their co-op campaign, the guest
   controls Scarlet. Later offer swapping roles and choosing keyboard or
   gamepad.
4. On a dropout pause the game briefly and try to reconnect automatically.
   If that fails, offer a retry or a return to the menu. Tell apart an
   invalid code, a full room, a different game version and an unavailable
   service.

The players need no accounts, extra software, public IP, manual address
exchange, port forwarding or router changes. Each needs their own install
with `CLAW.REZ` and a compatible game version. Not even a relay guarantees a
connection on a network that blocks all the traffic needed.

## Approved direction and technical choices

- **Room** — A Cloudflare Worker pairs two clients through a short code and
  hands them what they need to connect. Each room needs temporary state and
  atomic acceptance of exactly one guest. A Durable Object is the candidate.
  Regular game traffic must not flow through the Worker.
- **Transport** — ICE with STUN tries a direct path over IPv4 or IPv6. If the
  clients cannot connect directly, fall back to a TURN relay automatically.
  The player switches nothing. The original plan with UPnP, the public
  ntfy.sh mailbox and manual exchange of IPs or long codes is replaced by
  this.
- **Room protection** — A random code with a short lifetime and a limited
  number of attempts. Invalidate the code once connected. Use a separate
  temporary credential for reconnecting. Connect to the service over HTTPS;
  game traffic is encrypted, also through the relay. Never log codes,
  credentials or player addresses.
- **The library is an open choice.** Check e.g. WebRTC DataChannels through
  libdatachannel, Win32 support, licences and the build. ENet from the
  original plan is a candidate if a usable integration with ICE, TURN and
  encryption is shown. Do not maintain two different game protocols.
  [Why TURN](https://webrtc.org/getting-started/turn-server).

## Game model

The host simulates the whole world, including both players, bosses,
physics, randomness, dialogues and checkpoints. It saves to its own
`COOP-SAVES.XML`. The client sends input and draws the game state from its
own data. Never transfer graphics or sounds. Because of Box2D's variable
step and randomness, do not rely on identical simulation on both computers.

The default is 20 state frames per second with interpolation on the client.
Measure the response of jumps and attacks and, depending on the result,
change the rate or add local prediction. Tell continuous state apart from
reliably delivered events. Never play the same line or hit twice.

Start at `OpenClaw/Engine/GameApp/Coop.h`, `RauxControllableComponent.cpp`
and `BaseGameLogic.cpp`. `CoopSession` holds the pair's state. For the
network, identity, creation and destruction of objects, movement,
animations, health, projectiles, items, the HUD and sound events will also
need synchronising. Send values and IDs, never pointers. Keep the local
modes free of any internet dependency.

## Plan and completion criteria

| Phase | Status | Verify before marking done |
|---|---|---|
| 0 · Menu | Skeleton done | Host Game and Join Game are visible and disabled. |
| 1 · Local transport | Done | Two processes on one PC exchange input and numbered state without an account and without the cloud. Measure latency and reject another protocol version. |
| 2 · Playable LAN | Two instances on one PC, map 1 | On two instances movement, jumping, fighting, pickups, death, checkpoints and level transitions work. Only the host saves. |
| 3 · Rooms | Worker tested locally | The host creates a code, the second player joins, a third is refused. Check code expiry and room teardown. Locally first. |
| 4 · Internet | WebRTC round trip verified on one PC | On different networks verify a direct connection and a forced TURN relay. Measure data use in both modes. |
| 5 · Dropouts and comfort | Waiting | Verify reconnecting, resynchronisation after a return, pause, ping, error messages and hero choice. |

For every game change build with `sh build_win.sh`, run `& .\test-coop.ps1`
for local regression, and report the two-process network test separately,
with its command and result. Test two instances with separate saves and
logs.

## Local prototype on Windows

Build with `sh build_win.sh` and in PowerShell at the root run
`& .\test-online.ps1`. The test uses its own temporary folder and a copy of
the game. A second process (PowerShell) connects to the host
`openclaw-coop.exe --online-loopback`. Winsock UDP listens on 127.0.0.1 only,
on a port Windows picks. It is a development transport with no new Win32
library, no encryption and no LAN access. It does not replace the future
secure transport for the internet.

Version 1 uses 32-bit numbers in network byte order. The header holds the
CLAW tag, the version, the type and a session ID. Types 1 to 6 are hello,
accept, version mismatch, input, state and leave. Inputs carry a sequence
number, two axes and six buttons. The host ignores old or invalid packets.
After 250 ms without input it releases the controls, after 3 s it frees the
slot. At most 20 times a second it sends the frame number, the acknowledged
input, the time, both characters' positions and health, Scarlet's weapon,
ammo and bubble. The implementation is in `GameApp/Online.cpp`.

### Second instance

`test-viewer.ps1` starts two copies of the game in separate temporary
folders. The host reports its port in the log, the client starts with
`--online-view PORT`. Both windows must run on the same PC. The client sends
arrows, Space, left Ctrl and Alt, left Shift, right Ctrl and Backspace, or
gamepad input. Escape closes the client.

In `GameApp/Online.cpp` ViewHello (7) also asks for Draw (8). The client
assembles only complete frames, interpolates the camera and objects and
draws them in the host's order over its local map. PidLoader and
RauxControllableComponent assign IDs to images. On the client BaseGameApp
skips simulation during play. GameHUD reads the host's values. So far only
the first map; sound synchronisation and level transitions are missing.

## What the owner will need to provide

- **Nothing for now.** Phases 1 and 2 and a local room prototype need no
  account, domain, router access or payment method.
- **Before a public deployment** create or use their own Cloudflare account
  and log in locally to deploy the Worker. Check service availability,
  current plans and any billing requirement. No custom domain is planned for
  the prototype.
- **Before enabling TURN** confirm the budget. The default requirement is
  USD 0. Do not enable paid traffic without the owner's consent. If zero cost
  cannot be guaranteed, keep the public relay off and state the limitation.
  A usage alert by itself does not stop billing.
- **For the final test** two computers on different networks, ideally one on
  a mobile hotspot. No accounts are created for the players themselves.

### Operation and credentials

According to the [TURN pricing](https://developers.cloudflare.com/realtime/turn/faq/)
as checked on 19 Dec 2026, Cloudflare offers free STUN, and for TURN
1,000 GB before billing and USD 0.05/GB after that. Before enabling, also
check the [Workers limits](https://developers.cloudflare.com/workers/platform/pricing/).
The free quota is not a hard cost cap. Plan with the actually measured
volume of relay traffic.

The long-term TURN key belongs only in the backend's secret variables. The
game client only gets [temporary credentials](https://developers.cloudflare.com/realtime/turn/generate-credentials/).
Never put passwords or tokens in chat, documentation, the repository or the
EXE.

## Room service

In `online/`, run `npm ci` then `node test.mjs`. Wrangler starts an isolated
Worker and SQLite Durable Object. Codes last 180 seconds (1.5 seconds only
in tests). POST bodies carry the code and independent 32-byte tokens.
There are 30 signalling attempts and 180 polls per minute per source at
each rate limiter location. The host consumes the answer and closes the room.
TURN stays off unless explicitly enabled by an operator.

### Windows WebRTC bridge

With Go 1.27.5 on the build machine run `& .\online\build.ps1`. Ship
`claw-link.exe` and `claw-link-notices.txt` alongside the game. The companion
reads the operator HTTPS origin from `online-service.txt`. Only 127.0.0.1
allows plain HTTP for development. Players need neither Go nor Node.
From online/ run `node test.mjs --bridge` to test actual ICE, DTLS and
an unordered DataChannel with zero retries. The test sends 16 bytes in and
1168 back through two UDP sockets. Limit each message to 1200 bytes and
drop updates if the buffered amount reaches 64 KiB.

## Changelog

- **2026-12-20 · Codex · 4** — Local WebRTC test passed in 1.07 s, including room polling. Module verification and the license bundle passed. No external ICE or relay test yet.

- **2026-12-20 · Codex · 3** — The local Worker rejected a version mismatch and concurrent third player, protected the answer, and removed the room on close. See online/test.mjs.

- **2026-12-20 · Codex** — Started rooms and WebRTC alongside phase 2. Go/Pion runs in a bundled child process so the Win32 game can keep its existing loopback protocol. Public deployment and TURN spending are not authorised.

- **2026-12-19 · Claude · docs** — Translated to English, as everything
  published on GitHub is. Content unchanged.

- **2026-12-19 · Codex · 2** — In test-online.ps1 Scarlet returns after the elapsed stretch on a dropout. Five runs in a row passed; the cause of the original failure could not be confirmed. Clean build; test-viewer.ps1 now waits for 20 complete frames from Online.cpp and checks that COOP-SAVES.XML is absent. Previews in Build_Release/online-{host,viewer}-preview.png. Next: the map transition.

- **2026-12-19 · Codex · 2** — test-viewer.ps1 passed, 10,029 PIDs and 31 objects in the first frame. A temporary test of jump, movement and a shot showed ammo changing 10 → 9 and a 99.94 % pixel match for one pair of frames. On a repeat, test-online.ps1 failed the stop check.

- **2026-12-19 · Codex · 2** — Built the first client `--online-view PORT`.
  It transfers image IDs, the HUD and the camera. Verify with
  `& .\test-viewer.ps1` in two processes with separate folders.

- **2026-12-19 · Codex · 1** — `test-online.ps1` passed, 16 inputs,
  Scarlet x=623 → 745, no movement of Claw, weapon change, version check,
  sequencing and stop after a dropout. Average 53.8 ms, maximum 109 ms.

- **2026-12-19 · Codex · 1** — The delay did not help. Without a physical
  controller connected, `PumpMenuKeys` consumed the remote press before
  Scarlet. Reading the physical gamepad is now separate from the remote one;
  the original test timing is restored.

- **2026-12-19 · Codex · 1** — The Windows build passed. The first
  `test-online.ps1` moved Scarlet from x=623 to 747, Claw stayed at 689. A
  weapon switch right after the start did not take effect; repeating the
  test after the opening sequence.

- **2026-12-19 · Codex · 1** — Added the `Online.cpp` prototype and input for
  Scarlet through `--online-loopback`. The first CMake configuration refused
  linking from a subdirectory. Winsock moved to the root library list. Next:
  build and test.

- **2026-12-19 · Codex · design** — Agreed on a short code, automatic P2P
  and a TURN fallback. Added the handover status and test plan to
  `ONLINE.md` and the update rule to `AGENTS.md`. No game changes. Next:
  phase 1.

- **2026-12-19:** The O key in Multiplayer opens Online Coop. Disabled items
  use the original brown palette described in [COOP.md](COOP.md).

- **2026-12-19:** The main menu got an Online Coop page with disabled Host
  Game and Join Game items. It opens no network connection.

- **2026-12-19:** Wrote the online co-op plan from the owner's requirements
  (free, no sign-ups, no extra software). No code yet.
