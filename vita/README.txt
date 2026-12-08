Star Fighter (3DO, 1995) -- PS Vita test build 1
================================================
SDL2 port of the 3DO game Star Fighter (see the port repo
johnkeel105/3do-star-fighter-vita-sdl2). True widescreen is ON by
default on Vita (852x480, scaled to 960x544).

YOU MUST SUPPLY THE GAME DATA -- it is NOT in this VPK:
  Copy the SF_Resources folder to:
    ux0:data/starfighter/SF_Resources/
  (from the Star Fighter source release / your copy of the game data)

The game then keeps its saves and config.txt in:
    ux0:data/starfighter/
Logs (if something goes wrong, send these):
    ux0:data/starfighter/boot.log
    ux0:data/starfighter/perf.log

Controls (Vita pad):
  D-pad / left stick .. steer
  Cross .............. Select (menus) / Thrust (flight)
  Circle ............. ECM
  Square ............. Change camera view
  Triangle ........... (unused)
  L1 / L2 ............ Switch weapon
  R1 / R2 ............ Fire
  Start .............. Map
  Select ............. In-flight menu / Back

Test build 1 -- NOT hardware verified yet. Known: the port is
unfinished upstream (menus and the first moments of a mission are
tested; later missions are not). Videos play 4:3 centred.
