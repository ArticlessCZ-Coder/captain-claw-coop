# Online co-op for two players

## Handover between Codex and Claude

**Updated 2026-12-20 · Codex · Windows online beta**

Owner approved WebSocket fallback on Workers Free and publication after
tests. Worker deployment `c60ea7d1-c27c-45d6-b802-c00274066518` passed
public direct and forced relay tests with two game instances. Clients on
both PCs need the new build. Paid TURN remains off.

- **Done** — Public signalling, room expiry, one guest per code, Windows menu, Pion bridge and host-selected maps. The Worker is live on Workers Free. TURN is off.
- **Next step** — Play on two PCs on different networks. Check input latency, death, checkpoint recovery and map transitions under packet loss. Add a resumption ticket for full disconnects.
- **Who is working** — Nobody. Codex published [v2026.12.20.008](https://github.com/ArticlessCZ-Coder/captain-claw-coop/releases/tag/v2026.12.20.008) including a standalone replacement Update.exe. Older updaters do not replace themselves.
- **Blockers** — No second physical network is available in this workspace. The owner authorised only free service. Never activate paid relay traffic without new approval.
- **Last verified** — Host-selected voices and effects, four seconds of simulated packet loss and 20 fresh frames passed. The extracted Windows ZIP also passed test-viewer.ps1 -PublicRooms. Two isolated game instances on one PC. Local Worker via the actual menus loaded host-only level 2 and guest exit returned both to the menu. Public HTTPS pairing via test-viewer.ps1 -PublicRooms delivered 20 frames. A temporary level-finish event on the host took the viewer from 1 to 2 through the score screen without guest saves.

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

## Play online on Windows

Both players need the same build and their own CLAW.REZ. Start
`openclaw-coop.exe` and choose **Multiplayer → Online Coop**.

1. Choose **Host Game** for Claw. A, Enter or C copies the eight-character
   code. Send it privately to the other player. It expires in three minutes.
2. Choose **Join Game** for Scarlet. Type the code or paste with Ctrl+V.
   Case, spaces and dashes are ignored. With a controller use up/down to
   cycle letters, right to advance and left to correct. A or Enter connects.
3. The host chooses New Game or Load Game using their co-op progress.
   The guest follows automatically. Only the host saves. Use the same
   controls as [local co-op](COOP.md). Select the menu action with your pad
   to play on it. Guest Start or Escape leaves the session.
4. The game freezes host simulation after 1.5 seconds without guest input.
   The guest retries the handshake every 500 ms after a three-second timeout.
   A pause or score screen retains the last guest frame and shows a waiting
   message after one second. On a closed channel or after another 20 seconds
   of lost contact, return to the menu and create a fresh code.

There are no player accounts or manual router settings. Share codes only
with trusted friends. The signalling service exchanges temporary WebRTC
session descriptions, including network addresses. Direct connections expose
the connection address to the other player. Some networks block direct ICE.
After nine seconds without a direct channel, current builds automatically
try an encrypted WebSocket relay. Leave the game open while the backup
connects. If pairing fails, update both computers and create a fresh code.
The backup is for initial connection only. Relay sessions end after two
hours or when either socket closes. Free limits are shared with pairing.

## Approved direction and technical choices

- **Room** — A Cloudflare Worker pairs two clients through a short code and
  hands them what they need to connect. Each room needs temporary state and
  atomic acceptance of exactly one guest. A SQLite Durable Object serializes
  room operations. Normal gameplay packets go directly between players.
- **Transport** — The packaged Go companion uses Pion WebRTC v4 (ICE, STUN,
  DTLS and SCTP). Its stdin/stdout pipes carry setup information and status.
  Only the existing local UDP protocol crosses the encrypted DataChannel.
  No public UDP listener is added to the engine. Paid TURN requires
  separate approval. [Why TURN](https://webrtc.org/getting-started/turn-server).
- **Room protection** — HTTPS, random single-use codes, rate limits and
  independent ephemeral host and guest tokens. The Worker accepts only one
  upgraded socket per token after an answer. The clients exchange ephemeral
  certificates through trusted signalling and use mutual TLS 1.3 inside
  WSS. The Worker forwards encrypted records, clears the offer and answer
  at pairing and drops the session on disconnect. The Go bridge batches
  datagrams for up to 12 ms and bounds its outgoing queue at 64 packets.
  Never log codes, credentials or player addresses.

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
| 0 · Menu | Windows tested | Host Game and Join Game start pairing from the menu. |
| 1 · Local transport | Done | Two processes on one PC exchange input and numbered state without an account and without the cloud. Measure latency and reject another protocol version. |
| 2 · Playable LAN | Levels 1 and 2, effects and voices tested | On two instances movement, jumping, fighting, pickups, death, checkpoints and level transitions work. Only the host saves. |
| 3 · Rooms | Public HTTPS pairing tested | The host creates a code, the second player joins, a third is refused. Check code expiry and room teardown. Locally first. |
| 4 · Internet | Direct ICE failed between players. Published .008 relay and direct tests passed on one PC | Check two separate networks, latency and quota usage. |
| 5 · Dropouts and comfort | Packet gap recovered, RTT and version checks tested | Verify reconnecting, resynchronisation after a return, pause, ping, error messages and hero choice. |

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
skips simulation during play. GameHUD reads the host's values. Draw word 14 holds the level
number in bits 8 and up, and the charge bit in bit 0. Only levels 1–11
are accepted. On a change the viewer resets its scene after a full frame.
Looping ambience, score animations and resuming after process exit remain outstanding.

## Live service

`Build_Release/online-service.txt` contains the public origin
https://claw-coop-rooms.captain-claw-coop.workers.dev. On 2026-12-20 the owner authorised
deployment on Workers Free only. The operator registered the workers.dev
subdomain and deployed `online/worker.mjs` with Wrangler. No account data
belongs in the game package. Wrangler is for the operator only.
[Cloudflare SQLite Durable Objects on Workers Free](https://developers.cloudflare.com/durable-objects/platform/pricing/).

- **Before enabling TURN** confirm the budget. The default requirement is
  USD 0. Do not enable paid traffic without the owner's consent. If zero cost
  cannot be guaranteed, keep paid TURN off and state the limitation.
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

### Testing a blocked direct route

Set `CLAW_FORCE_RELAY=1` for both test processes to exclude direct ICE
candidates. Use `node games.mjs` in online/ for two local game menus or
`test-viewer.ps1 -PublicRooms -TimeoutSeconds 45` at the repository root.
Expect `route encrypted relay` on both ends. Clear the variable for normal
play. Worker Free quotas apply to incoming messages and active duration.
A relay failure can also indicate exhausted quota. There is no paid failover.

### Windows WebRTC bridge

With Go 1.27.5 on the build machine run `& .\online\build.ps1`. Ship
`claw-link.exe` and `claw-link-notices.txt` alongside the game. The companion
reads the operator HTTPS origin from `online-service.txt`. Only 127.0.0.1
allows plain HTTP for development. Players need neither Go nor Node.
From online/ run `node test.mjs --bridge` to test actual ICE, DTLS and
an unordered DataChannel with zero retries. The test sends 16 bytes in and
1168 back through two UDP sockets. Limit each message to 1200 bytes and
drop updates if the buffered amount reaches 64 KiB.

### End-to-end tests

- From online/ run `node games.mjs` to launch a local Worker and disposable
  game copies. The test drives only those windows. The code passes in memory
  via a localhost test server. It never uses the system clipboard.
- From the root run `& .\test-viewer.ps1 -PublicRooms` to use the live service
  and two real companion binaries, or omit the switch for loopback only.
- The full menu and viewer implementation lives in GameApp/Internet.cpp,
  GameApp/Online.cpp, BaseGameApp.cpp and UserInterface/UserInterface.cpp.
  Communication does not start in solo or local play.

### Windows test package

The local release for commit 1faf366 is
`Build_Release/Release/Captain-Claw-Coop-Online-1faf366.zip` (33,460,949 bytes).
SHA-256 `22A6E815E8FC1B318793E5A288580E7163030389E506CACF8C76720E62D4D23B`.
The ZIP stays outside Git. Extract to a new directory and add your own CLAW.REZ.
It includes the companion, addresses, notices and sources. The packaged
SDL2_gfx DLL uses the primitives and rotozoom sources from version 1.0.4,
with the legacy lrint fallback disabled for modern MSVC. This avoids
requiring the MSVCR120D debug runtime. See START-HERE.txt in the archive.

### Remote effects and dialogue

HumanView queues non-looping WAV events accepted by the host voice rules.
Online.cpp sends type 9 (40 bytes): header, serial, level, local sound ID,
volume, angle and distance. Match case-folded names against the local archive
and the two local voice folders. Missing takes are skipped. No filenames or
recordings are received. Repeat up to eight new events per tick over three
snapshots, with a 64-event deduplication window. Music stays local.

Run `node games.mjs` in online/ to verify SDL mixer acceptance of both types.
`& .\test-viewer.ps1 -PublicRooms -Interrupt -TimeoutSeconds 35` drops game
datagrams in both directions for four seconds while keeping the channel open.
It requires a fresh handshake and 20 new complete frames.

### Playtest diagnostics

Press F3 or click the right stick during online play to toggle role, build
and RTT. The build identifier is also on the room screen. GameApp/Online.cpp
sends a 24-byte ping (type 10) once a second. The guest echoes its timestamp
in a pong (type 11). The host measures using only its own clock and averages
three parts of the previous result with one part of the latest sample. The
next ping carries that average to the guest. The figure includes game-loop
and transport time, excludes rendering and ignores samples of one second
or more. Waiting and reconnecting messages take precedence.

Packaged companions compare version.txt in their signalling exchange. If
two marked releases differ, both players are asked to run Update.exe.
A development checkout or older companion without a marker may still join.
This check is for compatibility, not authentication.

### Reading a failed connection in log.txt

Since 2026-12-20 every step of a room is logged with `[ONLINE]`, and the
game keeps the previous run as `log-previous.txt`, so a player who restarts
before sending the log does not erase the attempt. Ask both players for both
files. Nothing logged contains the room code or an IP address:
`claw-link.exe` reports counts and kinds of candidates only.

| Line | Meaning |
|---|---|
| `Link started as host/guest, build ...` | The companion runs; the build is `dev` for a checkout. |
| `Link: ICE servers: N STUN, M TURN` | What the Worker offered. `0 TURN` means no relay. |
| `Link: own/host/guest candidates: host N, srflx N, relay N` | `srflx 0` on one side means its public address could not be learned (STUN blocked). |
| `Link: ICE checking` → `connected` / `failed` | Whether a direct route between the two networks was found. |
| `Link: route A -> B over udp` | The route in use: `host` = same LAN, `srflx`/`prflx` = across the internet, `relay` = TURN. |
| `Link: first packet to/from the partner` | Game traffic really crosses the channel in that direction. |
| `Link: data channel closed`, `Link: ERROR ...` | The link ended; the next line gives the message the player saw. |
| `Room created`, `Host chose level N`, `Host level running` | Room and game progress. |
| `Failed: <message>` | The message on screen. |

`Failed: Connection timed out` on the host while playing means no packet
from the guest for 20 s. Compare with the guest's log: if it has no
`first packet to the partner`, its game never attached; if it does, the
packets were lost on the route.

## Changelog

- **2026-12-20** Released .008 from 81a8707. Downloaded .008 binaries
  paired through the public relay with ICE candidates disabled on both
  ends. The guest received 20 complete frames and a remote sound effect.
  Next test two real networks. Paid TURN stays off.

- **2026-12-20** Deployed the encrypted WebSocket fallback on Workers Free.
  Public direct and no-candidate tests each delivered 20 complete frames.
  All 11 co-op levels, loopback and four-second interruption passed.

- **2026-12-20** With direct candidates disabled, two local Windows games fell back automatically, loaded level 2, exchanged audio events and returned to their menus.

- **2026-12-20** Local TLS relay and direct tests passed. Next test removes direct candidates.

- **2026-12-20** Codex investigating .007 direct ICE failure after answer and Windows updater file locks.

- **2026-12-20 · Claude · release** — Published v2026.12.20.007 with the owner's approval, targeting `298c4ba`: the connection diagnostics below. build_playtest.ps1 passed every test including TestBridge, games.mjs and TestRealPackage; the asset digest matches the ZIP (`d2019bb7…`). Next: a two-network attempt, then read both players' logs.

- **2026-12-20 · Claude · diagnostics** — An online attempt between two networks ended with "Connection timed out" on the host, and neither log held the attempt. The game and claw-link.exe now log every step of a room without codes or addresses (table above), and log.txt of the previous run is kept as log-previous.txt. Tested: go test, test-viewer.ps1 -PublicRooms (route host -> host on one PC), online/games.mjs, test-coop.ps1 levels 1–11, test-online.ps1. Not yet seen on two networks.

- **2026-12-20 · Claude · release** — Published v2026.12.20.006 as a GitHub prerelease with the owner's approval, targeting `418f8c6`: Scarlet's agile build and throwing knives, the gold ammo plate. The asset digest matches Codex's verified ZIP. Update.exe from .004 is not tested yet.

- **2026-12-20** Linked the .006 release handover for solo and co-op knives.

- **2026-12-20 · Claude · release** — Published v2026.12.20.004 as a GitHub prerelease with the owner's approval: step climbing (PHYSICS.md), the running-on-the-spot fix and the lit HOST/JOIN GAME labels. build_playtest.ps1 passed every test and TestRealPackage; the asset digest matches the ZIP.

- **2026-12-20 · Claude · release** — With the owner's approval published v2026.12.20.003 as a GitHub prerelease. The asset's SHA-256 digest matches the tested ZIP. Next: the two-network playtest.

- **2026-12-20 · Claude · package** — Codex ran out of tokens with tools/build_playtest.ps1 uncommitted. Claude ran it with the Go 1.27.5 copy in `%TEMP%\claw-go1275` (Go is not on the system PATH). test-coop.ps1 levels 1–11, test-online.ps1 (49.9 ms), packet gap, local Worker, TestBridge, two-game menu test and F3 stats passed. Fixed the packager's `build.cmd` call (see UPDATES.md). v2026.12.20.003 passed TestRealPackage. Two networks remain untested; nothing published.

- **2026-12-20 · Codex** — Both Pion peers rejected different marked builds and paired on matching versions. The game-window test passed F3 toggles, sound, RTT and exit. All 11 maps and public packet-gap recovery passed. Physical right stick clicks remain unverified.

- **2026-12-20 · Codex** — F3 showed and hid stats in both game windows and measured 15 ms initial RTT locally. Testing packaged release mismatch handling next.

- **2026-12-20 · Codex** — Started a connection overlay for testing builds and a version check for packaged releases. No Worker deployment needed.

- **2026-12-20 · Codex** — Audio, four-second packet gap, clean build, all 11 local levels, test-online.ps1 (49.8 ms), viewer and public pairing passed. Physical playback and different networks remain unverified.

- **2026-12-20 · Codex** — online/games.mjs verified playback of a voice and effect in the guest mixer, then return to the menu. Next verify recovery after four seconds without packets.

- **2026-12-20 · Codex** — Started sound replication and loss tests. No changes to the hosted service or TURN budget.

- **2026-12-20 · Codex · package** — Verified ZIP integrity, excluded original game data, saves and build logs. Extracted into a temporary directory, added CLAW.REZ only there and confirmed 20 frames over WebRTC with public signalling. No package uploaded.

- **2026-12-20 · Codex · verification** — Clean release build passed test-coop.ps1 levels 1–11, test-online.ps1 (49.9 ms average), test-viewer.ps1 and its -PublicRooms mode with 20 frames each. The two menu instances also passed online/games.mjs on level 2. Two distinct internet access networks and TURN remain untested.

- **2026-12-20 · Codex · 0/2/4/5** — Added active room menu, clipboard and controller entry, level sync, waiting overlay and guest exit. Two-game tests passed for public pairing, local menus, level 2, and return to menu. A temporary host test completed level 1 and verified level 2 loaded on the viewer. Removed the test hook and rebuilt.

- **2026-12-20 · Codex · 4** — Public certificate active. test-viewer.ps1 -PublicRooms passed with 20 frames and Go TestBridge passed in 2.09 s using the public service. Working on transient disconnects and returning to the menu.

- **2026-12-20 · Codex · 3/4** — Local two-game test passed on host-selected level 2. Published Worker 44aedba2-7074-458b-ab2e-6fde5913c3dd to the authorised free account without TURN. The new hostname initially returned a TLS handshake error. Retry test-viewer.ps1 -PublicRooms.

- **2026-12-20 · Codex · 0/2/4** — Host Game and Join Game exchanged 20 complete frames on level 1. The test incorrectly required an AI/physics regroup log on the guest. Move that assertion to the host in online/test-games.ps1.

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
