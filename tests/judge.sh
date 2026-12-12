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
ok() { name=$1; shift; [ -f "$f" ] || { echo "NONE $name"; return; }; if "$@"; then echo "PASS $name"; else echo "FAIL $name"; fi; }
all() { for c in "$@"; do eval "$c" || return 1; done; }

{

f=r01-luigi-on-a-sling-star.txt;   ok r01 all "has $f 'bind request t=1201 .*: 1'" "[ \$(count $f 'p2 .*bound 1') -ge 5 ]" "hasnot $f 'p1 \([^)]*\) bound 1'"
f=r02-luigi-grows-and-climbs.txt;  ok r02 all "has $f 'bind request t=14[0-9][0-9] .*: 1'" "[ \$(count $f 'p2 .*bound 1') -ge 20 ]"
f=r03-luigi-on-a-rope.txt;         ok r03 all "has $f 'bind request t=1201 .*: 1'" "[ \$(count $f 'p2 .*bound 1') -ge 10 ]"
f=r04-star-ball-player-2-can.txt;  ok r04 all "[ \$(count $f 'bind request.*: 0') -ge 10 ]" "hasnot $f 'bind request.*: 1'"
f=r05-star-ball-player-1-rid.txt;  ok r05 all "has $f 'rides along on player 1'" "has $f 'bind request.*: 1'" "hasnot $f 'respawning at partner'"
f=r06-manta-ray-player-1-rid.txt;  ok r06 all "has $f 'rides along on player 1'" "has $f 't=1202 p2 .*parked 1'"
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
f=m-talk1.txt;                     ok talk-p1 all "has $f 'busy 1 p2talk 0 .*split 0'" "hasnot $f 'the player is Luigi'" "has $f 'test done: talk'"
f=m-story3.txt;                    ok star-p1 all "has $f 'player 2 celebrates the star too'" "has $f 'test done: story 3'"
for n in hud60 hud30 timer purple astro luigisave prologue; do f=m-$n.txt; ok $n all "has $f 'test done'" "has $f 'player 2 joins|created next'"; done
f=m-epilogue.txt;                  ok epilogue all "hasnot $f 'created next'"
f=f-feed2.txt;                     ok feed-p2 all "has $f 'feed t=1580: wants (4[0-9]|5[0-9]), count 0, .*p2 feeds 1'"
f=f-feed1.txt;                     ok feed-p1 all "has $f 'feed t=1580: wants (4[0-9]|5[0-9]), count 0, .*p2 feeds 0'"
f=g-far.txt;                       ok life-far all "has $f 'p2 mode 0 life 6 .*clipped 0'"
f=g-pit.txt;                       ok pit all "has $f 'test done: pit'" "[ \$(count $f 'respawning at partner') -ge 2 ]" "[ \$(count $f 'created next') -eq 1 ]"
f=p-story2.txt;                    ok story2 all "has $f 'test done: story 2'"
f=z-pull-p1.txt;                   ok pull-p1 all "[ \$(count $f 'p1 \(-16[0-9][0-9] -209[0-9][0-9] -19[67][0-9][0-9]\) bound 1') -ge 5 ]" "hasnot $f 'parked 1 .*t=1[3-9]'"
f=z-pull-both.txt;                 ok pull-both all "[ \$(count $f 'p1 \(-16[0-9][0-9] .* bound 1 .*p2 \(-16[0-9][0-9] .* bound 1') -ge 5 ]"
f=z-collide.txt;                   ok collide all "has $f 'test done: collide'"
f=z-input.txt;                     ok input all "has $f 'test done: input'"
f=m-talk-drop.txt;                 ok talk-drop all "has $f 'player 2 talks'" "has $f 't=1291 p2 life 3 hidden 1 parked 1'" "has $f 't=14[0-9][0-9] cutscene ends'" "has $f 'player 2 joins'" "hasnot $f 'crash screen: error'" "has $f 'test done: talk'"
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
f=u-menus2.txt;    ok pause-btn all "has $f 'button pointed 1'" "has $f 'selected 1'" "has $f 'test done: menus 2'"
f=u-menus3.txt;    ok skip-flyin all "has $f 'player 2 joins'" "has $f 'test done: menus 3'"
f=u-menus4.txt;    ok first-person all "has $f 'p2 fp 1 look'" "has $f 'test done: menus 4'"
f=u-menus5.txt;    ok purple100 all "has $f '0 left, 100 collected'"
f=p-shop.txt;      ok shop all "has $f 'yes/no decided: yes 1'" "has $f 'star bits [0-9][0-9] '"
f=p-both.txt;      ok talk-both all "has $f 'player 2 talks'" "has $f 'test done: talk'"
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
} > judge.txt
cat judge.txt
echo "errors or stops in the round:"; grep -vE "errors 0, .*'test done'" round.txt
echo "PASS $(grep -c '^PASS' judge.txt), FAIL $(grep -c '^FAIL' judge.txt), NONE $(grep -c '^NONE' judge.txt)"
