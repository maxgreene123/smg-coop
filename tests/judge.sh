#!/bin/sh
# Judge a round of scripted tests (sh tests/round.sh) by each test's key log
# lines, in build/round/.
#
#   sh tests/judge.sh
#
# One line per test: PASS, FAIL, or NONE (the test did not run in this
# round: no log). Then the round's runs that had error lines or did not
# reach "test done", and the totals. A new test gets a line here: its log
# file, a short name, and the lines that must (has, count) or must not
# (hasnot) be in the log.
cd "$(dirname "$0")/../build/round" || exit 1
has() { grep -qE "$2" "$1" 2>/dev/null; }                 # file has a line matching
hasnot() { ! grep -qE "$2" "$1" 2>/dev/null; }
count() { grep -cE "$2" "$1" 2>/dev/null; }
inorder() { file=$1; shift; n=0; for p in "$@"; do n=$(grep -nE "$p" "$file" 2>/dev/null | awk -F: -v n="$n" '$1 > n { print $1; exit }'); [ -n "$n" ] || return 1; done; }  # lines matching each pattern, in this order
ok() { name=$1; shift; [ -f "$f" ] || { echo "NONE $name"; return; }; if "$@"; then echo "PASS $name"; else echo "FAIL $name"; fi; }
all() { for c in "$@"; do eval "$c" || return 1; done; }

{

f=r01-luigi-on-a-sling-star.txt;   ok r01 all "has $f 'bind request t=1201 .*: 1'" "[ \$(count $f 'p2 .*bound 1') -ge 5 ]" "hasnot $f 'p1 \([^)]*\) bound 1'"
f=r02-luigi-grows-and-climbs.txt;  ok r02 all "has $f 'bind request t=14[0-9][0-9] .*: 1'" "[ \$(count $f 'p2 .*bound 1') -ge 20 ]"
f=r03-luigi-on-a-rope.txt;         ok r03 all "has $f 'bind request t=1201 .*: 1'" "[ \$(count $f 'p2 .*bound 1') -ge 10 ]"
f=r04-star-ball-one-each.txt;      ok r04 all "has $f 'tilt Wii Remote 2: ball 1 push 0/1000 .* ball 2 push 1000/1000'" "has $f 'tilt Wii Remote 1: ball 1 push 1000/1000 .* ball 2 push 0/1000'" "[ \$(count $f 'Star Ball comes along') -eq 3 ]" "has $f 'rides t=1860 .* rider 1 dead 0 .* rider 1 away 0'" "has $f 'rides t=2040 .* rider 1 dead 0 .* rider 1 away 0'" "has $f 'rides t=2160 .* away 1 dead 1 . p2 parked 1'" "has $f 'rides t=2460 .* rider 1 dead 0 .* rider 1 away 0'" "has $f 'rides t=2640 .* star 1'" "[ \$(count $f 'cutscene starts') -eq 1 ]" "[ \$(count $f 'player 2 .* created') -eq 1 ]"
f=r05-star-ball-player-1-rid.txt;  ok r05 all "hasnot $f 'rides along on player 1'" "has $f 'bind request.*: 1'" "[ \$(count $f 'player 2 joins') -eq 1 ]" "[ \$(count $f 'player 2 .* created') -eq 1 ]"
f=r04b-star-ball-star-get.txt;     ok r04b all "has $f 'goal message to ball 2: 1'" "has $f 'player 1 celebrates the star too'" "has $f 'star get started, player 1 bound 0 celebrating 1 parked 0'" "has $f 'in the star get, player 1 bound 0 celebrating 1'" "has $f 'test done: rides'"
f=r06-manta-ray-player-1-rid.txt;  ok r06 all "has $f 'rides along on player 1'" "has $f 't=120[23] p2 .*parked 1'"
# (2026-12-12: in the manta ray's race player 2 has a ray of their own.)
f=r06b-manta-ray-one-each.txt;     ok r06b all "has $f 'rides along on player 1'" "has $f 'rays t=1[67][0-9][0-9] .* speed [1-4][0-9] rider 1 .* speed [1-4][0-9] rider 1 away 0'" "has $f 'tilt Wii Remote 2: ray 1 turn 0, ray 2 turn [1-9]'" "[ \$(count $f 'manta ray comes along') -ge 3 ]" "has $f 'rays t=19[0-9][0-9] .* away 1 . p2 parked 1'" "has $f 'manta ray: player 2 down, the miss is player 1.s too'" "[ \$(count $f 'player 2 .* created') -eq 2 ]" "has $f 'test done: rides'"
f=r07-star-ball-goal-p2-first.txt;  ok ball-goal2 all "inorder $f 'goal hole nrv 0x806a047c holds ball 2' 'goal hole nrv 0x806a0480 holds ball 2' 'goal hole nrv 0x806a047c holds ball 1' 'goal hole nrv 0x806a0480 holds ball 1' 'goal hole nrv 0x806a0478 holds ball 0' 'cutscene starts' 'star get started, taken by player 1' 'in the star get' 'test done: rides'" "[ \$(count $f 'cutscene starts') -eq 1 ]" "[ \$(count $f 'created next to player 1 .* in TamakoroExLv1Galaxy') -eq 1 ]" "hasnot $f 'time up'"
f=r07b-star-ball-goal-p1-first.txt; ok ball-goal1 all "inorder $f 'goal hole nrv 0x806a047c holds ball 1' 'goal hole nrv 0x806a0480 holds ball 1' 'goal hole nrv 0x806a047c holds ball 2' 'goal hole nrv 0x806a0480 holds ball 2' 'goal hole nrv 0x806a0478 holds ball 0' 'cutscene starts' 'star get started, taken by player 2' 'in the star get' 'test done: rides'" "[ \$(count $f 'cutscene starts') -eq 1 ]" "[ \$(count $f 'created next to player 1 .* in TamakoroExLv1Galaxy') -eq 1 ]" "hasnot $f 'time up'"
f=r09-rolling-gizmo-goal.txt;       ok gizmo all "has $f 'rides t=1[23][0-9]{2} . ball 1 nrv \S+ \([^)]*\) rider 1 .* ball 2 nrv \S+ \([^)]*\) rider 1'" "inorder $f 'goal hole nrv 0x806a0480 holds ball 2' 'goal hole nrv 0x806a0480 holds ball 1' 'goal hole nrv 0x806a0478 holds ball 0' 'star get started, taken by player 1' 'test done: rides'" "hasnot $f 'time up'"
f=r09b-melty-molten-ball-goal.txt;  ok melty-ball all "has $f 'rides t=1[23][0-9]{2} . ball 1 nrv \S+ \([^)]*\) rider 1 .* ball 2 nrv \S+ \([^)]*\) rider 1'" "inorder $f 'goal hole nrv 0x806a0480 holds ball 1' 'goal hole nrv 0x806a0480 holds ball 2' 'goal hole nrv 0x806a0478 holds ball 0' 'star get started, taken by player 2' 'test done: rides'" "hasnot $f 'time up'"
f=r09c-loopdeeswoop-goal.txt;       ok swoop all "inorder $f 'the race runs' 'manta ray comes along' 'nerve 0x806a025c rank 1 of 1, time [0-9]+ . judge at 1496[0-9]{2}, p1 at 14[0-9]{4}, p2 at 1496[0-9]{2}' 'nerve 0x806a0238 rank 1 of 1' 'player 2 joins' 'star get started, taken by player 1' 'in the star get' 'test done: rides'" "[ \$(count $f 'created next to player 1 .* in SurfingLv2Galaxy') -eq 1 ]" "hasnot $f 'time up'" "has $f 'cutscene starts: type 1 .* p2 parked 0'" "has $f 'explanation window: player 1'" "hasnot $f 'player 2 sits out the cutscene'"  # (2026-12-18: the explanation window keeps player 2 on the ray)
f=r08-manta-ray-goal-p2-first.txt;  ok ray-goal2 all "inorder $f 'the race runs' 'manta ray comes along' 'nerve 0x806a025c rank 1 of 1, time [0-9]+ . judge at 1479[0-9]{2}, p1 at 14[0-9]{4}, p2 at 1479[0-9]{2}' 'nerve 0x806a0238 rank 1 of 1' 'player 2 joins' 'star get started, taken by player 1' 'in the star get' 'test done: rides'" "[ \$(count $f 'created next to player 1 .* in SurfingLv1Galaxy') -eq 1 ]" "hasnot $f 'time up'"
f=r08b-manta-ray-goal-p1-first.txt; ok ray-goal1 all "inorder $f 'the race runs' 'manta ray comes along' 'nerve 0x806a025c rank 1 of 1, time [0-9]+ . judge at 1479[0-9]{2}, p1 at 1479[0-9]{2}, p2 at 14[0-9]{4}' 'nerve 0x806a0238 rank 1 of 1' 'player 2 joins' 'star get started, taken by player 2' 'in the star get' 'test done: rides'" "[ \$(count $f 'created next to player 1 .* in SurfingLv1Galaxy') -eq 1 ]" "hasnot $f 'time up'"
f=r07-bubble-player-2-gets-o.txt;  ok r07 all "has $f 'target caught'" "has $f 'blow t=1420: .*bubble \(-[0-9]+ '"
f=r08-luigi-on-a-warp-pad.txt;     ok r08 all "hasnot $f 'cam 1'" "has $f 'test done'"
f=r09-luigi-carries-and-thro.txt;  ok r09 all "has $f '806a0908'" "has $f '806a090c'" "has $f '806a091c'"
f=r10-luigi-picks-up-and-thr.txt;  ok r10 all "has $f '8069f384'" "has $f '8069f388'" "has $f '8069f38c'"
f=r11-torpedo-ted-homes-on-p.txt;  ok r11 all "has $f 'a shot comes out'" "[ \$(count $f 'aimed p1 0 p2 30') -ge 10 ]" "has $f 'p2 life 2'"
f=r12-bee-meter-replaces-the.txt;  ok r12 all "has $f 'sub meter 2 fly 1[0-7][0-9]'" "has $f 'fly 55'" "has $f 't=2340 .*fly 180'"
f=r13-fire.txt;                    ok r13 all "has $f 'p1 mode 0 life 3 \| p2 mode 2'"
f=r14-rainbow.txt;                 ok r14 all "has $f 'p1 mode 0 life 3 \| p2 mode 1'"
f=r15-life-mushroom.txt;           ok r15 all "has $f 'p1 mode 0 life 3 \| p2 mode 0 life 6'"
f=s-starbits.txt;                  ok starbits all "[ \$(count $f 'player 2 shoots a star bit') -ge 3 ]" "has $f 'goes to player 2'" "has $f 'phase E: count 46'" "has $f 'test done: starbits'"
f=s-features.txt;                  ok features all "has $f 'player 2 joins'" "has $f 'pending 0 1 lives 4/3'" "has $f 'player 1 down: respawning'" "has $f 'lives 3/3'" "[ \$(count $f 'created next') -eq 1 ]" "hasnot $f 'sits out the miss'"
f=s-pull-p2.txt;                   ok pull-p2 all "[ \$(count $f 'p2 \(-16[0-9][0-9] -20[89][0-9][0-9] -19[67][0-9][0-9]\) bound 1') -ge 5 ]" "hasnot $f 'p1 \([^)]*\) bound 1'"
f=s-cannon.txt;                    ok cannon-p2 all "has $f 'player 2 aims a cannon'" "has $f 'player 2 fires a cannon'"
f=s-pointer.txt;                   ok pointer all "has $f 'on player 2: half 1, .* 2[0-9] from the player'" "has $f 'test done'"
f=s-launch.txt;                    ok launch all "has $f 'bind request t=1201 .*: 1'" "has $f 'test done'"
f=s-talk3.txt;                     ok talk3 all "has $f 'prompt1 1 prompt2 1'" "has $f 'test done'"
f=s-star.txt;                      ok star-p2 all "has $f 'player 1 celebrates the star too'" "has $f 'star get started'" "has $f 'test done: story 3'"
f=c-cannon-p1.txt;                 ok cannon-p1 all "has $f 'test done'" "hasnot $f 'player 2 aims a cannon'"
f=x-auto.txt;                      ok auto all "has $f 'slow frames, 30 fps for a while'" "has $f 'back to 60 fps'"
f=x-default.txt;                   ok default all "has $f 'split 1, every frame 1'"
f=x-home.txt;                      ok home all "has $f 'HOME t=1200'" "has $f 'test done: home'"
f=x-memory.txt;                    ok memory all "has $f 'life meter costs'"
f=m-gaps.txt;                      ok gaps all "has $f 't=1160: pause menu closes \(Wii Remote 1 0, 2 1\)'" "has $f 't=1250: pause menu closes \(Wii Remote 1 1, 2 0\)'" "has $f 'power-up music: kept'" "has $f 'power-up music: stops'" "has $f 'may spin p1 0 p2 0'" "has $f 'lives 3/4'" "hasnot $f 'respawning at partner'"
f=m-first.txt;                     ok first all "[ \$(count $f 'first bee: demo 1 .*split 1') -ge 8 ]" "hasnot $f 'first bee: demo 1 .*split 0'" "has $f 'fly 55'"
f=m-bee.txt;                       ok bee all "has $f 'fly 55'" "has $f 'test done: powerup'"
f=m-pause.txt;                     ok pause all "has $f 't=1491 p2 .*split 0'" "has $f 't=1761 p2 .*split 1'" "has $f 'test done: pause'"
f=m-talk2.txt;                     ok talk-p2 all "has $f 'player 2 talks'" "has $f 'busy 1 p2talk 1 .*split 1'" "[ \$(count $f 'the player is Luigi') -ge 50 ]" "[ \$(count $f 'player 2 talks') -eq 4 ]" "has $f 'balloon t=1300: player 2.s 1, speaker at \([4-8][0-9][0-9] '"
f=m-talk-beak.txt;                 ok talk-beak all "has $f 'beak t=[0-9]*: player 2.s 1, speaker x -1'" "hasnot $f 'beak t=[0-9]*: player 2.s 1, speaker x [0-9]'"
f=m-talk2.txt;                     ok talk-beak-shown all "has $f 'beak t=[0-9]*: player 2.s 1, speaker x 6[0-9][0-9]'"
f=m-talk1.txt;                     ok talk-p1 all "has $f 'busy 1 p2talk 0 .*split 0'" "hasnot $f 'the player is Luigi'" "has $f 'test done: talk'"
f=m-story3.txt;                    ok star-p1 all "has $f 'player 2 celebrates the star too'" "has $f 'test done: story 3'"
for n in hud60 hud30 timer purple astro luigisave prologue; do f=m-$n.txt; ok $n all "has $f 'test done'" "has $f 'player 2 joins|created next'"; done
f=m-epilogue.txt;                  ok epilogue all "hasnot $f 'created next'"
f=f-feed2.txt;                     ok feed-p2 all "has $f 'feed t=1580: wants (4[0-9]|5[0-9]), count 0, .*p2 feeds 1'" "has $f 'feed t=1580 layouts: guidance frame1 0 frame2 0 text 0 drawn in half -1 . meter 1 follows Wii Remote 2, counter drawn in half 1'"
f=f-feed1.txt;                     ok feed-p1 all "has $f 'feed t=1580: wants (4[0-9]|5[0-9]), count 0, .*p2 feeds 0'" "has $f 'feed t=1580 layouts: .* meter 1 follows Wii Remote 1, counter drawn in half 0'" "hasnot $f 'frame2 1'"
f=f-feed-hide.txt;                 ok feed-hide all "has $f 'feed t=1580: wants 100, count 50, near 8 .*p2 feeds 0'"
f=f-feed2-off.txt;                 ok feed2-off all "has $f 'feed t=1440 layouts: .* meter 1 follows Wii Remote 2, counter drawn in half 1'" "has $f 'feed t=1580 layouts: guidance frame1 0 frame2 1 text 0 drawn in half 1'" "has $f 'test done: feed'"
f=f-feed1-off.txt;                 ok feed1-off all "has $f 'feed t=1440 layouts: .* meter 1 follows Wii Remote 1, counter drawn in half 0'" "has $f 'feed t=1580 layouts: guidance frame1 1 frame2 0 text 0 drawn in half 0'" "hasnot $f 'frame2 1'" "has $f 'test done: feed'"
f=f-feed1-away.txt;                ok feed1-away all "has $f 'feed t=1300: player 1 near 0, player 2 near 1'" "has $f 'feed t=1580: wants (4[0-9]|5[0-9]), count 0, .*p2 feeds 0'" "has $f 'feed t=1580 layouts: .* meter 1 follows Wii Remote 1, counter drawn in half 0'" "has $f 'test done: feed'"  # (2026-12-18: Wii Remote 1 feeds, player 2 alone near: still player 1's meter)
f=g-far.txt;                       ok life-far all "has $f 'p2 mode 0 life 6 .*clipped 0'"
f=g-pit.txt;                       ok pit all "has $f 'test done: pit'" "[ \$(count $f 'respawning at partner') -ge 2 ]" "[ \$(count $f 'created next') -eq 1 ]"
f=p-story2.txt;                    ok story2 all "has $f 'test done: story 2'"
f=z-pull-p1.txt;                   ok pull-p1 all "[ \$(count $f 'p1 \(-16[0-9][0-9] -209[0-9][0-9] -19[67][0-9][0-9]\) bound 1') -ge 5 ]" "hasnot $f 'parked 1 .*t=1[3-9]'"
f=z-pull-both.txt;                 ok pull-both all "[ \$(count $f 'p1 \(-16[0-9][0-9] .* bound 1 .*p2 \(-16[0-9][0-9] .* bound 1') -ge 5 ]"
f=z-collide.txt;                   ok collide all "has $f 'test done: collide'"
f=z-input.txt;                     ok input all "has $f 'test done: input'"
f=m-talk-drop.txt;                 ok talk-drop all "has $f 'player 2 talks'" "has $f 't=1291 p2 life 3 hidden 1 parked 1'" "has $f 't=14[0-9][0-9] cutscene ends'" "has $f 'player 2 joins'" "hasnot $f 'crash screen: error'" "has $f 'test done: talk'"
# (Row 57: Wii Remote 1's pointer read after the left half, the remote gone over the stage end, back with no scene: the old code read through a null scene, 0x8039D450 address 0x10.)
f=x-pointer-end.txt;               ok pointer-end all "has $f 'pointer drop t=1290: .*split 1, read half 0'" "has $f 'pointer drop: Wii Remote 1.s pointer back at frame [0-9]+ \(read half -1, draw ready [01], camera 0\)'" "hasnot $f 'pointer half 0 read at frame [0-9]+: Wii Remote 1, .*camera 0'" "hasnot $f 'crash screen: error'" "has $f 'test done: pointer end'"
f=g-pit-out1.txt;                 ok pit-out1 all "has $f 'test done: pit out'" "hasnot $f 'player 1 down: respawning'" "[ \$(count $f 'created next') -eq 2 ]" "has $f 't=1300 pit out: pending 0 0 lives 3/3'" "hasnot $f 'lives 2/'"
f=g-pit-out2.txt;                  ok pit-out2 all "has $f 'test done: pit out'" "has $f 'player 1 down: respawning'" "has $f 't=1106 pit out: pending 0 0 lives 3/0'" "[ \$(count $f 'created next') -eq 1 ]" "hasnot $f 'lives 2/'"
f=z-pit-same.txt;                  ok pit-same all "has $f 'test done: pit'" "[ \$(count $f 'respawning at partner') -ge 2 ]" "[ \$(count $f 'created next') -eq 1 ]"
f=z-areas4.txt;                    ok areas4 all "has $f 'flip panel .*p2 on it 1, nerve changed 1'"
f=z-areas6.txt;                    ok areas6 all "has $f 'fire bars'" "has $f 'p2 .*life 2'"
f=z-hazard.txt;                    ok hazard all "has $f 'hazard RESULT FireBar: held p2 touched [0-9]+ frames, hit [1-9]'" "has $f 'hazard RESULT LavaGeyser: held p2 touched [0-9]+ frames, hit [1-9]'"
f=z-talk1.txt;                     ok talk-p1b all "has $f 'test done: talk'"
for n in w-peach60 w-peach30 w-beach30 w-kingfin w-plane w-bowser w-turn x-beach60; do f=$n.txt; ok $n all "has $f 'test done'"; done
# (Tests added in session 6, 2026-12-07 and 08.)
f=k-pods2.txt;     ok pods2 all "has $f '0x806a1a74'" "has $f '0x806a1a78'" "hasnot $f 'p1 \([^)]*\) bound 1'"
f=e-ray-end.txt;   ok ray-end all "has $f 'ride end message ef sent: 1'" "[ \$(count $f 'player 2 joins') -ge 2 ]"
f=n-hide.txt;      ok hide all "has $f 'test done'" "hasnot $f 'p2 \([^)]*\) bound 1'"
f=n-stroke.txt;    ok stroke all "has $f 'pointer 2 strokes .* spin 1[0-9][0-9]/1000'" "hasnot $f 'pointer 1 strokes .* spin [1-9][0-9][0-9]/1000'"
f=n-kill.txt;      ok beam-kill all "has $f 'player 2 lets go'" "has $f 'second round'" "[ \$(count $f 'p2 \([^)]*\) bound 1') -ge 15 ]"
f=o-capsule2.txt;  ok capsule2 all "[ \$(count $f 'p2 \([^)]*\) bound 1') -ge 10 ]"
f=o-capsule1.txt;  ok capsule1 all "[ \$(count $f 'p1 \([^)]*\) bound 1') -ge 5 ]" "hasnot $f 'parked 1 .*t=1[3-9]'"
f=o-fluff2.txt;    ok fluff2 all "[ \$(count $f 'p2 \([^)]*\) bound 1') -ge 5 ]" "hasnot $f 'p1 \([^)]*\) bound 1'"
f=v-miss.txt;      ok can-miss all "has $f 'player 2 fires a cannon'" "[ \$(count $f 'player 2 down') -eq 1 ]"
f=v-two.txt;       ok can-two all "has $f 'player 1 fires a cannon'" "has $f 'player 2 fires a cannon'"
f=v-b.txt;         ok can-b all "has $f 'player 2 aims a cannon'" "hasnot $f 'fires a cannon'"
f=q-kari.txt;      ok kari all "has $f 'cling 2 on p2'" "hasnot $f 'cling [1-9] on p1'"
f=q-koopa.txt;     ok koopa all "has $f 'held 0x[0-9a-f]+ dead 0: [0-9]+ from the player, 2[0-9][0-9][0-9][0-9] from the other'"
f=q-poi.txt;       ok poihana all "has $f '8069fcdc'"
f=q-redstar.txt;   ok redstar all "has $f 'p2 mode 7'" "has $f 'flying 1'" "hasnot $f 'p1 mode [1-9]'"
f=q-torch.txt;     ok torch all "has $f 'nrv 0x806a0548'"
f=q-goomba.txt;    ok goomba all "has $f 'test done: enemies'" "hasnot $f 'p1 [^|]*life [012] '"
f=u-menus1.txt;    ok game-over all "has $f 'player 1 down: respawning at partner'" "[ \$(count $f 'player 2 down with no lives left') -eq 2 ]" "has $f 'quit without saving 0, found 1.*pointing 1 1'" "has $f 'quit without saving 1, found 1.*pointing 1 1'" "has $f 'after the game over: FileSelect, lives 4/4'" "has $f 'test done: menus 1'"
f=u-menus2.txt;    ok pause-btn all "has $f 'button pointed 1'" "has $f 'selected 1'" "has $f 'test done: menus 2'"
f=u-menus3.txt;    ok skip-flyin all "has $f 'player 2 joins'" "has $f 'test done: menus 3'"
f=u-menus4.txt;    ok first-person all "has $f 'p2 fp 1 look'" "has $f 'test done: menus 4'"
f=u-menus5.txt;    ok purple100 all "has $f '0 left, 100 collected'"
# (2026-12-18: story progress without a save, MP_DEBUG_PROGRESS: the Observatory, its domes, the selects.)
f=u-feedastro.txt; ok feed-astro all "has $f 'progress: 20 stars'" "has $f 'feed t=1100: Hungry Luma at .* dead 0'" "has $f 'feed t=1580: wants 3[0-9]{2}, count 0, .*p2 feeds 1'" "has $f 'feed t=1580 layouts: .* meter 1 follows Wii Remote 2, counter drawn in half 1'"
f=u-rosalina.txt;  ok rosalina all "inorder $f 'progress: 20 stars' 'player 2 talks' 'busy 1 p2talk 1 . p2 pose 1 .* p1 pose 1 listening 1' 'cutscene ends' 'test done: talk'"
f=u-mapluma.txt;   ok map-b2 all "inorder $f 'player 2 talks' 'map t=[0-9]+: open, mode 0 . talk busy 1 p2talk 1' 'map t=[0-9]+: closed' 'test done: map'"
f=u-mapback.txt;   ok map-back2 all "inorder $f 'player 2 talks' 'map t=[0-9]+: open' 'back button hidden 0 pointing 1' 'map t=[0-9]+: closed' 'test done: map'"
f=u-domeselect.txt; ok dome-select all "inorder $f 'step 1, the galaxy select waits' 'pointed 0x[0-9a-f]+ \(the galaxy 1\)' 'step 2, the galaxy.s window shows' 'step 3, the scenario select shows' 'created next to' 'test done: select'"
f=u-scenario.txt;  ok scenario-p2 all "has $f 'in EggStarGalaxy scenario 1'" "has $f 'test done: select'"
f=p-shop.txt;      ok shop all "has $f 'yes/no decided: yes 1'" "has $f 'star bits [0-9][0-9] '"
f=p-both.txt;      ok talk-both all "has $f 'player 2 talks'" "has $f 'test done: talk'"
f=p-race2.txt;     ok race-p2 all "has $f 'yes/no decided: yes 1'" "has $f 'race t=[0-9]*: nerve 0x806a025c rank 1 of 5'" "has $f 'race t=[0-9]*: nerve 0x806a0238 rank 1 of 5'" "has $f 'player 1 celebrates the star too'" "[ \$(count $f 'created next to') -eq 1 ]" "has $f 'test done: talk'"
f=p-race1.txt;     ok race-p1 all "has $f 'yes/no decided: yes 1'" "has $f 'race t=[0-9]*: nerve 0x806a025c rank 1 of 5'" "has $f 'race t=[0-9]*: nerve 0x806a0238 rank 1 of 5'" "has $f 'player 2 celebrates the star too'" "[ \$(count $f 'created next to') -eq 1 ]" "has $f 'test done: talk'"
f=p-race2-gone.txt; ok race-p2-gone all "has $f 'race t=2[12][0-9][0-9]: player 2 at .* judge at -?[0-9]{1,4}, p2 parked 1'" "has $f 'race t=[0-9]*: nerve 0x806a025c rank 1 of 5'" "has $f 'race t=[0-9]*: nerve 0x806a0238 rank 1 of 5'" "has $f 'test done: talk'"  # (2026-12-18: player 2 gone while far ahead: the judge back to player 1)
f=p-race-lost.txt; ok race-lost all "has $f 'yes/no decided: yes 1'" "has $f 'race t=[0-9]*: nerve 0x806a0260 rank [2-5] of 5'" "has $f 'race t=[0-9]*: nerve 0x806a0238 rank [2-5] of 5'" "has $f 'race lost 1: the stage starts again'" "[ \$(count $f 'created next to') -eq 2 ]" "has $f 'race lost 1: again t=[0-9]*: p1 free 1 .* p2 parked 0 hidden 0'" "has $f 'test done: race lost'"
f=p-boo2.txt;      ok boo-p2 all "has $f 'yes/no decided: yes 1'" "has $f 'race t=[0-9]*: nerve 0x806a025c rank 1 of 2'" "has $f 'race t=[0-9]*: nerve 0x806a0238 rank 1 of 2'" "[ \$(count $f 'player 2 joins') -ge 3 ]" "[ \$(count $f 'created next to') -eq 1 ]" "has $f 'test done: talk'"
f=p-boo1.txt;      ok boo-p1 all "has $f 'yes/no decided: yes 1'" "has $f 'race t=[0-9]*: nerve 0x806a025c rank 1 of 2'" "has $f 'race t=[0-9]*: nerve 0x806a0238 rank 1 of 2'" "[ \$(count $f 'player 2 joins') -ge 3 ]" "[ \$(count $f 'created next to') -eq 1 ]" "has $f 'test done: talk'"
f=p-cosmic2.txt;   ok cosmic-p2 all "has $f 'Cosmic Mario nerve 0x806a18bc'" "has $f 'player 2 takes the star'" "has $f 'player 1 celebrates the star too'" "has $f 'Cosmic Mario nerve 0x806a18a8'" "hasnot $f 'Cosmic Mario nerve 0x806a18a4'" "has $f 'star-get demo 1'" "has $f 'test done: cosmic'"
f=p-cosmic1.txt;   ok cosmic-p1 all "has $f 'Cosmic Mario nerve 0x806a18bc'" "has $f 'player 1 takes the star'" "has $f 'player 2 celebrates the star too'" "has $f 'Cosmic Mario nerve 0x806a18a8'" "hasnot $f 'Cosmic Mario nerve 0x806a18a4'" "has $f 'star-get demo 1'" "has $f 'test done: cosmic'"
f=p-upcan2.txt;    ok upcan2 all "has $f 'player 2 fires a cannon'"
# (Tests added on 2026-12-09.)
f=y-camarea.txt;   ok camera-area all "has $f 't=1160 inside: .*c:0451 zone 10 type 0 .*dot 999'" "has $f 't=1300 inside: .*dot 999'" "has $f 't=1350 inside: .*dot 99[0-9]'" "has $f 't=1460 outside: .*camera \(-?[0-9]+ 0 -9[0-9][0-9]\)/1000 dot -9999'" "has $f 't=1700 p1 camera: .*dot 999'" "has $f 'test done: camera area'"
# (Tests added on 2026-12-10, after the first crash on a real Wii.)
f=m-newgame.txt;   ok newgame all "has $f 'cutscene starts'" "has $f 'cutscene ends'" "has $f 'player 2 joins'" "has $f 'test done'"
# (x-hang hangs on purpose: its run ends at the hang detector's crash screen, and the round counts 1 error line for it.)
f=x-hang.txt;      ok hang all "has $f 'hanging on purpose'" "has $f 'crash screen: error 0 at 0x804[0-9a-f]+ .*address 0xd5'" "has $f 'crash screen: stack .* lr 0x806[cd]'"
# (2026-12-10, from play on the Wii: player 2's camera is its own; the Gateway Galaxy's story; player 2 starts the bunnies' chase.)
f=y-follow.txt;    ok follow all "has $f 'test done: follow'" "[ \$(count $f 'follow r=') -ge 45 ]" "[ \$(count $f 'follow r=') -eq \$(count $f 'follow r=.* turned 1000') ]" "[ \$(grep 'follow r=' $f | sed 's/.*cam back //; s/ fwd.*//' | sort -u | wc -l) -eq 1 ]"
f=p-gateway.txt;   ok gateway all "[ \$(count $f 'cutscene starts') -ge 3 ]" "has $f 'explanation window'" "has $f 'spin permission 1'" "has $f 'last cutscene is over: may spin p1 1 p2 1'"
f=p-bunny.txt;     ok bunny all "has $f 'player 2 beside the bunny'" "[ \$(count $f 'cutscene starts') -ge 2 ]" "hasnot $f 'no cutscene'"
# (2026-12-11: a camera area whose camera stands at a fixed point.)
f=y-campoint.txt;  ok camera-point all "has $f 't=1200 inside: .*type 5 point \(-6148 -17004 -14931\) .*dot 999 eye \(-6148 -17004 -14931\)'" "has $f 't=1300 inside: .*dot 999'" "has $f 't=1340 inside: .*dot 99[0-9]'" "has $f 't=1700 p1 camera: .*dot (999|1000) eye \(-6148 -17004 -14931\)'" "has $f 'test done: camera area'"
f=y-camtower.txt;  ok camera-tower all "has $f 't=1200 walk: .*c:0028 zone 0 type 1 .*dot 99[0-9]'" "has $f 't=15[89]0 walk: p2 \(-?[0-9]{1,3} .*c:0028 zone 0 type 1 .*dot 99[0-9]'" "hasnot $f ' snap: '" "has $f 't=1700 p1 camera: .*type 1 .*dot 99[0-9]'" "has $f 'test done: camera area'"
f=y-camwalk.txt;   ok camera-walk all "has $f 't=1[23][0-9][0-9] area changed: .*type 5 point \(8273 2468 -12248\)'" "[ \$(count $f ' blend: turn .* eye step [1-9][0-9]{2} ') -ge 15 ]" "has $f 't=1[45][0-9][0-9] area changed: .*c:0028 zone 0 type 1'" "hasnot $f ' snap: '" "has $f 't=15[89]0 walk: .*c:0028 .*dot 99[0-9]'" "has $f 'test done: camera area'"
f=y-camswim.txt;   ok camera-swim all "has $f 'area changed: .*cat 4 c:014d zone 3 type 1'" "has $f 't=12[5-9]0 walk: .*cat 4 c:014d .*dot 99[0-9]'" "has $f 't=15[0-5]0 walk: p2 \([0-9]{3} .*cat 4 c:014d .*dot 99[0-9]'" "hasnot $f ' snap: '" "has $f 'test done: camera area'"
f=y-campointfix.txt; ok camera-pointfix all "has $f 't=1200 inside: .*type 4 point \(-4592 2157 -2252\) .*dot 99[0-9] eye \(-4592 2157 -2252\)'" "has $f 't=1700 p1 camera: .*type 4 .*eye \(-4592 2157 -2252\)'" "has $f 'test done: camera area'"
# (2026-12-11: player 1's place and camera, from the opening's end to the
# script's end, are the unmodified game's to the unit: with player 2 standing
# (y-follow), and with player 2 running, jumping and turning their own camera
# (y-follow2). y-follow0 is the game without player 2.)
p1cam() { grep 'follow ' "$1" 2>/dev/null | sed 's/ | p2.*//'; }
f=y-follow0.txt;   ok follow-vanilla all "has $f 'test done: follow'" "[ \$(count $f 'follow ') -ge 55 ]"
f=y-follow2.txt;   ok follow-busy all "has $f 'test done: follow'" "[ \"\$(p1cam y-follow2.txt)\" = \"\$(p1cam y-follow0.txt)\" ]"
f=y-follow.txt;    ok follow-same all "[ \"\$(p1cam y-follow.txt)\" = \"\$(p1cam y-follow0.txt)\" ]"
# (2026-12-11: a daredevil comet: either player's hit is the game's miss.)
f=u-menus6.txt;    ok daredevil all "has $f 'start 1, daredevil 1'" "has $f 'daredevil comet: player 2 down'" "[ \$(count $f 'sits out the miss') -eq 2 ]" "[ \$(count $f 'the comet.s retry, yes') -eq 2 ]" "hasnot $f 'respawning at partner'" "has $f 'test done: menus 6'"
# (2026-12-12: a camera shake of a player's own shakes that player's half
# only; the world's shakes both.)
f=y-shake.txt;     ok shake all "has $f 'shake t=1203: half 1 0, half 2 -[0-9]{4}'" "has $f 'shake t=1303: half 1 -[0-9]{4,}, half 2 0'" "has $f 'shake t=1403: half 1 (-[0-9]{4,}), half 2 \1'" "has $f 'test done: shake'"
# (2026-12-12: the setting "When close: One screen".)
f=y-together.txt;  ok together all "has $f 'together t=10[0-9][0-9]: split 0 one screen 1'" "has $f 'together t=1300: split 1 one screen 0'" "has $f 'together t=19[0-9][0-9]: split 0 one screen 1'" "has $f 'together t=2101: split 1 one screen 0, 1600 apart'" "has $f 'together t=2[12][0-9][0-9]: split 0 one screen 1'" "has $f 'test done: together'"
# (2026-12-12: the 30 fps split and the Auto fall-back leave player 1's camera the game's too.)
f=y-follow30.txt;  ok follow-30fps all "[ \"\$(p1cam y-follow30.txt)\" = \"\$(p1cam y-follow0.txt)\" ]"
f=y-follow-slow.txt; ok follow-slow all "[ \"\$(p1cam y-follow-slow.txt)\" = \"\$(p1cam y-follow0.txt)\" ]"
# (2026-12-12, sandbox "rows": springs, coconuts, the Bee flower, the leaking pipe, 2D sections, the turning beam,
# signs, the split line, the bomb game.)
f=t-spring2.txt;   ok spring all "[ \$(count $f 'bind request .*sensor type 63: 1') -ge 3 ]" "has $f 'p2 .*nrv 0x806a093c'" "hasnot $f 'p1 \([^)]*\) bound 1'" "hasnot $f 'cam 1'"
f=t-coconut2.txt;  ok coconut all "has $f 'act 3: nrv 0x806a05d0'" "has $f 'act 4: nrv 0x806a05d0'" "has $f 'test done: enemies'"
f=t-beeflower2.txt; ok beeflower all "has $f 'p1 mode 0 p2 mode 4'" "[ \$(count $f 'target nrv 0x806a04c8 .* ground 1 mode 4') -ge 30 ]" "hasnot $f 'target nrv 0x806a04cc'" "has $f 'test done: form'"
f=t-bunny.txt;     ok balloon all "[ \$(count $f 'player 2 put 500 above') -ge 8 ]" "has $f 'ground pound lands'" "hasnot $f 'player 2 talks'" "has $f 'test done: t=4200'"  # (2026-12-18: the Star Bunny's balloon calls near player 2 are no talks)
f=t-swimbox60.txt; ok swimbox60 all "[ \$(count $f 'screen box .* player 2.s, half 0, x ([0-9]|[0-9][0-9]|[0-2][0-9][0-9]) ') -ge 10 ]" "[ \$(count $f 'screen box .* player 2.s, half 1, x (3[2-9][0-9]|[4-6][0-9][0-9]) ') -ge 10 ]" "hasnot $f 'half 1, x ([0-9]|[0-9][0-9]|[0-2][0-9][0-9]|3[01][0-9]) '" "has $f 'test done: areas 7'"  # (2026-12-18: both swim in the deep lake (water area 4; in the beach pool, area 0, the swimming camera area puts both cameras above the water: no box, for Mario too); each half's box inside that half; frames: no stray patch)
f=t-swimbox30.txt; ok swimbox30 all "[ \$(count $f 'screen box .* half 1, x (3[2-9][0-9]|[4-6][0-9][0-9]) ') -ge 10 ]" "hasnot $f 'half 1, x ([0-9]|[0-9][0-9]|[0-2][0-9][0-9]|3[01][0-9]) '" "has $f 'test done: areas 7'"
f=t-flip2.txt;     ok flip2 all "inorder $f 'spot t=12[0-9]0 p2 .* up \(0 99 0\)/100' 'spot t=1[3-8][0-9]0 p2 .* up \(-99 0 0\)/100'" "has $f 'p2 camera .* up \(-99 [0-9] 0\)/100 water 0 plane 1'" "has $f 'test done: areas 8'"  # (2026-12-18: Luigi's spin turns Dreadnought's quarter-roll room; frames 1440, 1735. Spot at the arrow switch's hit sensor (y 9750): with the camera on the stage's side (+z) Luigi faces +z, as Mario does, and from y 9953 neither reaches it)
f=t-bits-far.txt;  ok bits-far all "has $f 'player 2 put at \(6900 8220 45950\)'" "[ \$(count $f 'player 2 shoots a star bit from') -ge 2 ]" "has $f 'phase B: count .* [1-9][0-9]{4} from p1'" "has $f 'star bit at .* goes to player 2'" "has $f 'phase D: .* to a player 1'" "has $f 'test done: starbits'"  # (2026-12-18: player 2 48000 from player 1 in Beach Bowl)
f=t-haze.txt;      ok haze all "[ \$(count $f 'indirect particles .* drawn in half 0') -ge 3 ]" "[ \$(count $f 'indirect particles .* drawn in half 1') -ge 3 ]" "has $f 'test done: areas 6'"  # (2026-12-18: fire bars' indirect particles in both halves; frames 1135, 1255)
f=t-punch2.txt;    ok punch2 all "has $f 'punching mushroom punched: rumbles Wii Remote 2'" "hasnot $f 'rumbles Wii Remote 1'" "has $f 'test done: enemies'"  # (2026-12-18: the punch runs in player 2's scope: Wii Remote 2 rumbles)
f=t-punch1.txt;    ok punch1 all "has $f 'punching mushroom punched: rumbles Wii Remote 1'" "hasnot $f 'rumbles Wii Remote 2'" "has $f 'test done: enemies'"
f=t-leakpipe2.txt; ok leakpipe all "[ \$(count $f 'target nrv 0x806a10ec step 0 .*dead 0 .* ground 1 mode 3 .*p1 mode 0') -ge 30 ]" "has $f 'test done: form'"
f=t-mm3-2d.txt;    ok mm3-2d all "has $f 'p2 camera .*up \(37 92 0\)/100 water 0 plane 1 forward \(0 0 99\)/100'" "hasnot $f 'p2 camera .*up \(0 -99 0\)/100 water 0 plane 1'" "hasnot $f 'player 2 down'"
f=t-dark-2d.txt;   ok dark-2d all "has $f 'spot t=17[0-9]0 p2 .* plane 1 '" "has $f 'spot t=17[0-9]0 p2 camera looks \(-?[0-9] -?[0-9]+ -9[0-9]\)/100'" "hasnot $f 'p2 camera looks \([^ ]+ [^ ]+ [1-9][0-9]\)/100'" "has $f 'test done: areas 8'"  # (WIP 65: Matter Splatter's dark room seen from -z, as its camera area: the reveal volumes show with player 1 far)
f=t-beam2.txt;     ok beam all "has $f 'hazard RESULT BeamGoRoundBeam: held p2 touched [1-9][0-9]* frames, hit [1-9].*down 1 .*other p1 touched 0, hit 0'" "[ \$(count $f 'player 2 down: respawning') -eq 1 ]"
f=t-sign2.txt;     ok sign all "has $f 'player 2 talks'" "has $f 'busy 1 p2talk 1 . p2 pose 1 .* p1 pose 1 listening 1'" "has $f 'test done: talk'"
f=t-signs3.txt;    ok signs all "has $f 'prompt1 1 prompt2 1'" "has $f 'player 1 takes the talk director with A'" "has $f 'starts: player 1 with character 1'" "has $f 'starts: player 2 with character 2'"
f=t-starline.txt;  ok starline all "has $f 'Wii Remote 2 at \(416 [0-9]+\) half 1 read 1'" "has $f 'player 2 shoots a star bit'" "has $f 'p2shot 1'"
f=t-bomb2.txt;     ok bomb all "has $f 'yes/no decided: yes 1'" "has $f 'a cutscene far from player 1 starts'" "has $f 'cutscene ends: p1 \(29948 7304 21133\)'" "has $f 'watch .*nrv 0x806a12cc'"
# (2026-12-12: the boss fights of tests/fights.txt, each to its end with player 2 attacking: sh tests/round.sh tests/fights.txt)
f=bowser1-p2.txt; ok fight-bowser1 all "has $f 'star get started'" "has $f 'test done: fight'"
f=airship-p2.txt; ok fight-airship all "has $f 'star get started'" "has $f 'test done: fight'" "[ \$(count $f 'player 2.s shell hits Bowser Jr..s ship \(the game.s collision\)') -ge 3 ]" "hasnot $f 'attacks .*message'"  # (2026-12-18: Koopa shells thrown at the ship)
f=airship-story.txt; ok fight-airship-story all "has $f 'star get started'" "inorder $f 'next scene AstroGalaxy, player 2 in it' 'story cutscene in AstroGalaxy: started 1' 'cutscene ends' 'story cutscene in AstroGalaxy: started 1' 'test done: fight'"  # (2026-12-18: with MP_DEBUG_PROGRESS=0 the Observatory's return cutscene runs, 0 errors)
f=megaleg-p2.txt; ok fight-megaleg all "has $f 'star get started'" "has $f 'test done: fight'" "has $f 'player 2.s Bullet Bill breaks Megaleg.s dome \(the game.s collision\)'" "has $f 'player 2.s Bullet Bill breaks Megaleg.s core \(the game.s collision\)'" "hasnot $f 'attacks .*message'"  # (2026-12-18: Bullet Bills led into his dome and core)
f=bowser2-p2.txt; ok fight-bowser2 all "has $f 'star get started'" "has $f 'test done: fight'"
f=bowser3-p2.txt; ok fight-bowser3 all "has $f 'star get started'" "has $f 'test done: fight'" "has $f 'player 2.s spin hits Bowser in battle 1 \(the game.s collision\)'" "has $f 'player 2.s punching mushroom hits Bowser in battle 2 \(the game.s collision\)'" "hasnot $f 'message to Bowser.s (ChaseRollFace|AttackRollReceiver)'"  # (2026-12-18: his rolls, real attacks)
f=kaliente-p2.txt; ok fight-kaliente all "has $f 'star get started'" "has $f 'test done: fight'"
f=fierydino-p2.txt; ok fight-fierydino all "has $f 'star get started'" "has $f 'test done: fight'"
f=topmaniac-p2.txt; ok fight-topmaniac all "has $f 'star get started'" "has $f 'test done: fight'"
f=bugaboom-p2.txt; ok fight-bugaboom all "has $f 'star get started'" "has $f 'test done: fight'"
f=undergrunt-p2.txt; ok fight-undergrunt all "[ \$(count $f 'fight t=.* player 2 attacks') -ge 3 ]" "has $f 'boss nrv .* dead 1'" "has $f 'test done: t=2400'"  # (no star in this fight: it ends by MP_DEBUG_END)
f=tarantox-p2.txt; ok fight-tarantox all "has $f 'star get started'" "has $f 'test done: fight'" "[ \$(count $f 'player 2.s sling pod hits Tarantox, aimed at his .* \(the game.s collision\)') -ge 5 ]" "hasnot $f 'sling pod message'"  # (2026-12-18: real sling pod shots)
f=tarantox-both.txt; ok fight-tarantox-both all "has $f 'star get started'" "has $f 'test done: fight'" "[ \$(count $f 'player 2.s sling pod hits Tarantox, aimed at his .* \(the game.s collision\)') -ge 5 ]" "[ \$(count $f 'partner pod .* p1 bound 1') -ge 10 ]"  # (2026-12-18: player 1 sits in a pod of their own all fight)
f=boo-p2.txt; ok fight-boo all "has $f 'star get started'" "has $f 'test done: fight'"
# (2026-12-12: the same fights with player 1 attacking and taking the star, player 2 beside: sh tests/round.sh tests/fights-p1.txt)
f=bowser1-p1.txt; ok fight1-bowser1 all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'"
f=airship-p1.txt; ok fight1-airship all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'" "[ \$(count $f 'player 1.s shell hits Bowser Jr..s ship \(the game.s collision\)') -ge 3 ]" "hasnot $f 'player 2.s shell'"
f=megaleg-p1.txt; ok fight1-megaleg all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'" "has $f 'player 1.s Bullet Bill breaks Megaleg.s dome \(the game.s collision\)'" "has $f 'player 1.s Bullet Bill breaks Megaleg.s core \(the game.s collision\)'"
f=bowser2-p1.txt; ok fight1-bowser2 all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'"
f=bowser3-p1.txt; ok fight1-bowser3 all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'" "has $f 'player 1.s spin hits Bowser in battle 1 \(the game.s collision\)'" "has $f 'player 1.s punching mushroom hits Bowser in battle 2 \(the game.s collision\)'" "hasnot $f 'message to Bowser.s (ChaseRollFace|AttackRollReceiver)'"
f=kaliente-p1.txt; ok fight1-kaliente all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'"
f=fierydino-p1.txt; ok fight1-fierydino all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'"
f=topmaniac-p1.txt; ok fight1-topmaniac all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'"
f=bugaboom-p1.txt; ok fight1-bugaboom all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'"
f=undergrunt-p1.txt; ok fight1-undergrunt all "[ \$(count $f 'fight t=.* player 1 attacks') -ge 3 ]" "has $f 'boss nrv .* dead 1'" "has $f 'test done: t=2400'" "hasnot $f 'player 2 attacks'"
f=tarantox-p1.txt; ok fight1-tarantox all "has $f 'star get started'" "has $f 'test done: fight'" "hasnot $f 'player 2 attacks'" "[ \$(count $f 'player 1.s sling pod hits Tarantox, aimed at his .* \(the game.s collision\)') -ge 5 ]" "hasnot $f 'player 2.s sling pod'"
f=boo-p1.txt; ok fight1-boo all "has $f 'star get started'" "has $f 'test done: fight'" "has $f 'player 1 goes for the Bomb Boo'" "hasnot $f 'player 2 goes for'"
} > judge.txt
cat judge.txt
echo "errors or stops in the round:"; grep -vE "errors 0, .*'test done" round.txt
echo "PASS $(grep -c '^PASS' judge.txt), FAIL $(grep -c '^FAIL' judge.txt), NONE $(grep -c '^NONE' judge.txt)"
