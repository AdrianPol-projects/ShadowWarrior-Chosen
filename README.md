# SW Chosen

Shadow Warrior with **online lobbies without port forwarding**, a **LAN game finder**, a **live game dashboard** and **touch controls**, for **Windows, Linux (PC and ARM), macOS, Android, iPad/iPhone and web browsers**. It is VoidSW (the Shadow Warrior port in [NBlood](https://github.com/nukeykt/NBlood)) with the multiplayer and platform work from [NotBlood Chosen](https://github.com/AdrianPol-projects/NotBlood-Chosen). Every player in a network game needs the same version; all platforms of one version play together.

**Downloads:** [releases](https://github.com/AdrianPol-projects/ShadowWarrior-Chosen/releases). Web browsers (no install): every SW Chosen server serves the game at `/play/` ([how it works](platform/Web/README.md)).

Unzip, put your `SW.GRP` next to the game and start it. Shadow Warrior Classic Complete or Classic Redux (GOG, Steam), the CD, or the free shareware version all work. The game files are not included.

**What SW Chosen adds to VoidSW**
* **MULTIPLAYER** in the main menu (until now network games needed command line options):
  * **PLAY WITH BOTS**: WangBang against up to 7 computer players (4 difficulties), offline.
  * **Match types** (*Match* on the PLAY WITH BOTS page and in the host's *Net Options*; bots play them all, in bot matches and network games):
    * **Gun Game**: every kill gives the next weapon (Uzi, riot gun, rail gun, missiles, guardian head, grenades, shurikens, then the sword); a sword kill wins.
    * **Last Man Standing**: 3 lives each; who is out stays down; the last one left wins the round.
    * **Juggernaut**: the first to score becomes the juggernaut (300 health, bigger); who kills them becomes it; 10 kills as the juggernaut win.
  * **Co-op saves**: SAVE GAME in a co-op network game saves on every machine (level and everybody's gear); the host picks it with *Co-op* in *Net Options* and the level starts again with the saved gear (by player name).
  * **Bots in network games**: the host's *Other Options* have *Bots* and *Bot Skill*; the host plays the bots, so LAN games and online lobbies (public or with the server key) can mix people and bots. Everybody sees them as players, the lobby list counts them and the website's live view shows them. Command line: `-hostbotsN`, `-botskillN` (0-3).
  * **PLAYERS**: how many play (2-8). Shadow Warrior's network game waits until all of them are there.
  * **HOST LAN GAME**: waits for the players, then the NETWORK GAME screen: game type (WangBang, co-op, ...), level, limits, START GAME.
  * **FIND LAN GAMES**: the games waiting on your network; pick one to join.
  * **ONLINE**: your server's address and key, then **HOST A LOBBY** or **FIND LOBBIES**. No port forwarding: the game traffic goes through a relay server: the public one, sw.pi-mole.com (leave SERVER empty), or your own ([SERVER.md](SERVER.md)). Lobbies can have a password.
  * **LEAVE NETWORK GAME**.
* **Live dashboard** in the browser: lobbies, players' health, armor, weapons, keys, a live level map and an event list. Chat lines of a network game show on the dashboard, and lines written on the dashboard show in the game.
* **Touch devices** (Android, iPad, phones and tablets in the browser): on-screen stick, finger look, fire/jump/duck/use buttons, a weapon picker, gyro aiming, a layout editor; the buttons hide while a controller is connected.
* **Web version**: the whole game in Safari, Chrome, Edge or Firefox, installable as an app that works offline; your files stay in the browser.
* **macOS** app for Apple Silicon and Intel, **Android** keeps everything in the `ShadowWarrior` folder of the main storage, **iPad** in Files > On My iPad > SW Chosen.
* Engine fixes for network games set up after the start (a second network setup reused the old socket and a stale "ready" flag).

Building: `.github/workflows/release.yml` (all platforms), `platform/Android`, `platform/iOS`, `platform/Web`; on Linux `make sw`. The relay server is NotBlood Chosen's `server/` with `SITE=sw` ([SERVER.md](SERVER.md)); the public one is sw.pi-mole.com.

## Public online lobbies

Anybody can play online, with no account, no key and no port forwarding: the public server
**[sw.pi-mole.com](https://sw.pi-mole.com/)** keeps a list of lobbies that everyone sees and can join. Desktop, Android and browser
players play together (everybody needs the same version).

- **Host a lobby:** MULTIPLAYER › **ONLINE** › HOST A LOBBY (bots and the match type are in the game options). In a web browser: open **https://sw.pi-mole.com/play/**, pick your game files once
  (they stay in the browser), then host the same way.
- **Join a lobby:** MULTIPLAYER › ONLINE › FIND LOBBIES, then pick one (command line: `-online-join "name"`). Or open **https://sw.pi-mole.com/**, the live page with every lobby, and click
  **Join in browser** under one: the game starts in the browser and goes straight into that lobby.
- **Lobby settings** (the host):
  - **Password** (optional): makes the lobby private: only players who type the same password get in.
  - Shadow Warrior's network game keeps every machine in step from the first moment, so players join a lobby
    before its game starts (not during it).
- **Limits:** the server is a small Raspberry Pi, so it runs at most **4 public lobbies of this game at once**
  (and a limited number of players). When they are all taken, a new lobby says the server is busy: try again later.
  Whoever has the server's **key** (ONLINE › *KEY*) can always host and connect, even when the public slots are full.


## Acknowledgments

VoidSW by the NBlood contributors (based on JFShadowWarrior by Jonathon Fowler and the EDuke32 engine work), NBlood by nukeykt and contributors, NotBlood by clipmove, EDuke32 by the EDuke32 team, the Build engine by Ken Silverman, Shadow Warrior by 3D Realms. See [AUTHORS.md](AUTHORS.md). Shadow Warrior is a trademark of its owners; this project contains no game data.

GPL 2 (game code) and the Build license (engine), see `package/common`.
