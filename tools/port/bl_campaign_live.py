"""VS III and BL live-objective test. Separate test binary, headless scratch cards.
Use --build then --routes 1000,1111,0000,0111,V100,V011 with Windows build-rel.
Use --report on the resulting events.txt for per-attempt results.
For the VS III portrait and save regression, build with --branch, then use
--branch --routes V100,V100 --installed-mods. A stalled row fails the run.
Use --retry for one alternate strategy after a loss. --continuous stops each
route after its first unrecovered defeat and forbids manual branch selection.
No objective or battle result overrides. An unsuccessful attempt is recorded
and the next scenario is selected independently for coverage.
"""
import argparse
import os
from pathlib import Path
import bl_campaign_verify as base
import subprocess
import tempfile
import time

ROOT, BUILD = base.ROOT, base.BUILD
DATA = ROOT.parent / "data-vs3"
EXE = BUILD / "campaign_bot_test.exe"
PROBES = {k: v for k, v in base.PROBES.items()
          if k.startswith("src/ui/") or k == "port/game/sdk_vi.c"}
PROBES.update({name: [] for name in (
    "src/game/main_unit_vs3_a.cpp", "src/camera/camera_vs3_b.cpp", "src/stage/s_grd.cpp", "src/zoid/zoid_vs3_a.cpp",
    "src/game/main_unit_vs3_loop.cpp", "src/text/closeLoop.c", "src/ui/ttl_main_save_a.cpp")})

NAV = r'''
    // Follow the valley on st17 instead of aiming into the cliff beside spawn.
    static const int valley[][2] = {
        {-590,-260},{-369,-407},{-88,-660},{204,-744},{540,-648},
        {850,-631},{1110,-383},{1310,-70},{1490,205},{1600,470},
        {1610,690},{1470,930},{1200,1140},{1080,1130},{943,980},
        {874,720},{870,475},{765,310},{535,156},{270,-65},
        {54,-130},{-184,-105},{-438,0},{-655,65},{-905,148},
        {-1093,300},{-1075,444},{-942,518},{-615,519},{-230,523},
        {-86,478},{-60,310},{-77,215},{-400,222},{-540,247},{-740,310}
    };
    static int mark;
    if (t==1) mark=0;
    if (mgI.kind==3 && (GameMode.map==57 || GameMode.map==67)) {
        while (mark < int(sizeof(valley)/sizeof(valley[0]))) {
            float x=valley[mark][0]-p.position[0], z=valley[mark][1]-p.position[2];
            if (x*x+z*z>48*48) { *dx=x; *dz=z; break; }
            OSReport("BLTEST WAYPOINT %d t=%d\n",mark,t);
            ++mark;
        }
    }
'''

PILOT = Path(__file__).with_name("mission_bot_navigation.h").read_text() + r'''
extern "C" {
int bot_include[100], bot_draw[100];
int bl_frames, bot_retry, bot_allow_retry, bot_continuous, bot_extra_final;
float *probe_object(int index, int type);
int probe_goal(float *dx, float *dz, int *kind, float *range, int *stuck, int *jump)
{
    if (gameStartF || gameEndF) return -1;
    const ZoidState &p = Zoid[0];
    static MissionNavigator nav;
    static int previous, blocked;
    static float lastX, lastZ;
    int t = ++bl_frames;
    float px=p.position[0], pz=p.position[2];
    if (t==1) {
        nav.reset();
        previous=-1;
        blocked=0;
        lastX=px;
        lastZ=pz;
    } else if (t%60==0) {
        float x=px-lastX,z=pz-lastZ;
        blocked=x*x+z*z<64 ? blocked+1 : 0;
        lastX=px;
        lastZ=pz;
    }
    *stuck=blocked;
    int target = -1;
    float best = 1e20f;
    *kind = mgI.kind;
    auto consider = [&](int index, const float *position, float weight) {
        float x = position[0]-p.position[0], z = position[2]-p.position[2];
        float score = (x*x + z*z)*weight*(index==previous ? .42f : 1.f);
        if (score < best) { best = score; target = index; *dx=x; *dz=z; }
    };
    if (mgI.kind == 3) {
        *dx = mgI.x-p.position[0];
        *dz = mgI.z-p.position[2];
    } else if (mgI.kind == 1) {
        for (int i=0; i<50; ++i) {
            const float *obj = probe_object(i,mgI.id);
            if (obj) consider(i+16,obj,1);
        }
    } else {
        for (int i=1; i<16; ++i) {
            const ZoidState &z = Zoid[i];
            if (!z.joint || z.slot == p.slot || z.death_started) continue;
            bool priority = (mgI.kind == 2 || mgI.kind == 6) && z.type == mgI.id;
            consider(i,z.position,priority ? .001f : .3f+float(z.health)/(1+z.max_health));
        }
    }
    previous=target;
    *range=sqrtf(*dx * *dx + *dz * *dz);
    if (t == 1 || t % 1200 == 0)
        OSReport("BLTEST TICK %d t=%d kind=%d model=%d hp=%d kills=%d x=%d z=%d y=%d enemy=%d enemy_hp=%d d=%d time=%d\n",
                 GameMode.map,t,mgI.kind,p.type,p.health,p.kills,(int)p.position[0],(int)p.position[2],(int)p.position[1],
                 target,target<0||target>=16?0:Zoid[target].health,(int)sqrtf((*dx)*(*dx) + (*dz)*(*dz)),gameTime);
    if (!PORT_IS_BL_CAMPAIGN && GameMode.map==71) {
        // Approach each step from the lower side, then enter the slalom on the left.
        static int leg;
        if (t==1) leg=0;
        if (!leg && pz<-227) leg=1;
        if (leg==1 && px>209) leg=2;
        if (leg==0) {
            float lane=pz>-50 ? -250 : pz>-123 ? -224 : pz>-146 ? -275 : -223;
            *dx=lane-px;
            *dz=pz>-50 ? -90-pz : (px-lane>15 || px-lane<-15) ? -5 : -48;
        } else if (leg==1) {
            // Keep the centre line of the stepping stones over the pit.
            *dx=pz>-249 && px<-205 ? 2 : 45;
            *dz=-260-pz;
            *jump=0;
            const int ledges[]={-180,-70,10,80,170};
            for (int edge : ledges) {
                float gap=edge-px;
                if (gap>=0 && gap<(bot_retry ? 5 : 10)) *jump=1;
            }
        }
        else if (pz<188) {
            float lane=pz<-119 ? 219 : pz<-65 ? 280 : pz<-15 ? 219 :
                       pz<35 ? 280 : pz<85 ? 219 : pz<137 ? 280 : 219;
            *dx=lane-px;
            *dz=(*dx>20 || *dx<-20) ? 6 : 32;
        }
    } else if (*range>48 && (mgI.kind!=3 || GameMode.map!=6 || bot_retry)) {
        nav.steer(t,target,px,pz,*dx,*dz);
    }
    return target;
}
}
'''

PAD = r'''
        if (GameMode[1] == 4 && zoid->index == 0) {
            float dx=0, dz=0;
            int kind=-1;
            float distance=0;
            int stuck=0, jump=-1;
            int aim = probe_goal(&dx,&dz,&kind,&distance,&stuck,&jump);
            const int t = bl_frames;
            const bool locked = aim>=16 ? ext->b_1e87 && ext->object_index_1e89 == aim-16 :
                zoid->target_pending && zoid->target_slot == aim;
            const bool travel = kind == 3;
            const bool melee = aim>=0 && distance<(aim>=16 ? 32 : bot_retry ? 25 : 34);
            const bool circle = locked && !travel && !melee &&
                (aim>=16 ? distance<65 : bot_retry && distance<130);
            const bool approach = travel || (aim>=0 && distance>12);
            float direction = atan2f(dx,dz)-camera->yaw;
            if (circle) {
                direction += (t/210%2 ? 1.f : -1.f)*(distance<65 ? 1.85f : 1.30f);
            } else if (approach && (!travel || bot_retry) && stuck>=2 && t%60<32) direction += stuck/3%2 ? 1.45f : -1.45f;
            pad->stick_x = approach ? -sinf(direction) : 0;
            pad->stick_y = approach ? cosf(direction) : 0;
            pad->pressed_5b = travel && zoid->target_pending;
            pad->pressed_5c = aim>=0 && !locked && t%6==1;
            pad->held_42 = aim>=0 && !melee && distance<(kind==4 ? 650 : 320) && t%50<48;
            pad->held_45 = pad->held_42 && distance<150 && t%200<28;
            pad->held_47 = travel || (!stuck && distance>85);
            pad->pressed_60 = melee && t%6==0;
            pad->pressed_61 = aim>=0 && !melee && t%(bot_retry ? 180 : 330)==0;
            pad->pressed_5e = jump>=0 ? jump : approach && (travel ? t%110==0 :
                (stuck && t%60==0) || (bot_retry && circle && t%145==0));
            pad->pressed_4f = locked && t%240==0;
        }
'''

FARM = r'''
    if (GameMode.game_type == 4) {
        if (bl_save != 2 && i > 1) {
            int chosen = IveSave[0].zoid_slot;
            int score = 0;
            for (int j=0; j<i; ++j) {
                int id = IveSave[0].owned_zoids[j];
                if (id<0 || id>=300) continue;
                IveSave[0].zoid_slot = j;
                int rating=probe_score(id,bot_retry);
                if (!PORT_IS_BL_CAMPAIGN && bot_retry && id==171) rating+=5000;
                if (!chkMapFly_vs3(0) && rating>score) {
                    chosen=j;
                    score=rating;
                }
            }
            IveSave[0].zoid_slot = chosen;
        }
        if (bl_save == 3 && (GameMode.map == 17 || GameMode.map == 4 || GameMode.map == 64 || GameMode.map == 31 ||
                            GameMode.map == 41 || GameMode.map == 14 || GameMode.map == 54)) bl_save=0;
        const GameSaveRecord &s = IveSave[0];
        unsigned hash = 0;
        for (int i=0; i<50; ++i) hash = hash*31 + (unsigned char)s.system_flags[i];
        OSReport("BLTEST %s country=%d stage=%d pilot=%d slot=%d model=%d count=%d flags=%u\n",
                 bl_save == 2 ? "RESTORED" : "STATE", s.country,s.stage,s.field_1600,
                 s.zoid_slot,s.owned_zoids[s.zoid_slot],s.owned_zoid_count,hash);
        if (bl_save == 2) bl_save = 3;
    }
'''


def instrument(src, edits):
    if edits or src.name == "sdk_vi.c":
        s = base.instrument(src, edits).decode("latin1")
    else:
        s = src.read_bytes().decode("latin1").replace("\r\n", "\n")

    def change(old, new):
        nonlocal s
        if old not in s:
            raise ValueError(old)
        s = s.replace(old, new, 1)

    if src.name == "ttl_main_vs3_title.cpp":
        change("choice = {1, 1,", "choice = {1, route[0] != 'V',")
        s = 'extern "C" { int bl_save; extern int bot_include[100], bot_draw[100]; extern int bot_retry, bot_allow_retry, bot_continuous, bot_extra_final; }\n' + s
        change("bl_path = route + 1;", '''bl_path = route + 1;
        const char *include=getenv("ZOIDS_BOT_INCLUDE");
        const char *draw=getenv("ZOIDS_BOT_DRAW");
        for (int i=0; i<100; ++i) {
            bot_include[i]=!include || include[i]=='1';
            bot_draw[i]=draw && draw[i]=='1';
        }
        bot_retry = 0;
        bot_extra_final = getenv("ZOIDS_BOT_EXTRA_FINAL") != nullptr;
        bot_allow_retry = getenv("ZOIDS_BOT_RETRY") != nullptr;
        bot_continuous = getenv("ZOIDS_BOT_CONTINUOUS") != nullptr;''')
        change("route[0]-'0'", "route[0]=='V' ? 0 : route[0]-'0'")
        if DETOUR:
            change("int bl_save;", "int bl_save = 3;")
            change("bl_path = nullptr;", "bl_path = nullptr; bl_save=3;")
        else:
            change('bl_path = nullptr;', 'bl_path = nullptr; bl_save = 0;')
        change('if (route && !bl_path)', r'''if (bl_save == 1) {
        OSReport("BLTEST LOAD mask=%x\n", saves);
        bl_save = 2;
        choice = {1,route[0] != 'V',PORT_MAIN_MENU_SELECTOR_LOAD,0,-1};
    } else if (route && !bl_path)''')
    elif src.name == "ttl_main_demo.cpp":
        change("        menu_sDispMissionDemo();\n        MenuDemoSkipFlag = 1;", r'''        menu_sDispMissionDemo();
        static int previous=-1, frames;
        if (previous != menudemop) {
            frames=0;
            previous=menudemop;
        }
        if (PORT_IS_BL_CAMPAIGN) MenuDemoSkipFlag = 1;
        else if (++frames == 600 && (!menudemoanmend[0] || !menudemoanmend[1])) {
            OSReport("BLTEST STALL stage=%d row=%d left=%d:%d:%d right=%d:%d:%d\n",
                     GameMode.map,menudemop,menudemocha[0],menudemocha[1],menudemoanmend[0],
                     menudemocha[3],menudemocha[4],menudemoanmend[1]);
        }''')
    elif src.name == "ttl_main_vs3_mission.cpp":
        s = 'extern "C" { extern int bl_save, bl_frames, bot_retry; int probe_score(int,int); }\n' + s
        change('    IveSave[0].owned_zoid_count = i;', '    IveSave[0].owned_zoid_count = i;\n    bl_frames = 0;\n' + FARM)
        change("PORT_IS_BL_CAMPAIGN && menumode", "GameMode.game_type == 4 && menumode")
        change('menufarmcl[0] = menufarmsl[0] = 4;', 'menufarmcl[0] = menufarmsl[0] = bl_save == 0 ? 3 : 4;')
        change('if (vs3_farm_system_input', '''if (bl_save == 1) {
                            menufarmcl[menumode] = menufarmsl[menumode] = 3;
                            sPad1->pressed_a = 1;
                        }
                        if (vs3_farm_system_input''')
        change('ret = ttlMenuBatSaveLoad(1);', r'''ret = ttlMenuBatSaveLoad(1);
                                OSReport("BLTEST WRITE %d\n",ret);
                                bl_save = 1;''')
        if DETOUR:
            change("if (bl_save == 3 &&", "if (false &&")
    elif src.name == "ttl_main_save_a.cpp":
        change('''                menu_sDispSaveLoadNotice();
                clrYesNoMsg();
            } else {
                if (menu_SlotDataOn''', '''                menu_sDispSaveLoadNotice();
                clrYesNoMsg();
                sPad1->field_5E = 1;
            } else {
                if (menu_SlotDataOn''')
    elif src.name == "ttl_main_vs3_main.cpp":
        s = 'extern "C" { extern int bot_include[100], bot_retry, bot_allow_retry, bot_continuous, bot_extra_final; }\n' + s
        change("if (GameMode.win == 2) {", "if (GameMode.win == 2) { bot_retry=0;")
        if BRANCH:
            change('    ttlMenuLoadZoid();\n            /* fall through */', r'''    if (GameMode.map < 33 && GameMode.map != 16 && GameMode.map != 17 &&
                GameMode.map != 18 && GameMode.map != 20 && GameMode.map != 2) {
                OSReport("BLTEST SKIP %d\n",GameMode.map);
                GameMode.map = ++IveSave[0].stage;
                IveSave[0].next_stage = GameMode.map;
                menu = 101;
                break;
            }
            ttlMenuLoadZoid();
            /* fall through */''')
            change('            menufncStoryMode01();', r'''            static int visits;
            if (GameMode.map == 39 && ++visits == 2) {
                OSReport("BLTEST SELECT 39 -> 60\n");
                GameMode.map = IveSave[0].stage = IveSave[0].next_stage = 60;
            }
            menufncStoryMode01();''')
        elif not DETOUR:
            change('    ttlMenuLoadZoid();\n            /* fall through */', r'''    if (GameMode.map < 100 && !bot_include[GameMode.map]) {
                OSReport("BLTEST SKIP %d\n",GameMode.map);
                GameMode.map = ++IveSave[0].stage;
                IveSave[0].next_stage = GameMode.map;
                menu = 101;
                break;
            }
            ttlMenuLoadZoid();
            /* fall through */''')
            change('            menufncStoryMode01();', r'''            if (!PORT_IS_BL_CAMPAIGN && GameMode.map==39 && bot_extra_final) {
                OSReport("BLTEST SELECT 39 -> 60\n");
                GameMode.map = IveSave[0].stage = IveSave[0].next_stage = 60;
            }
            menufncStoryMode01();''')
        change('if (GameMode.win == 3) {', '''if (GameMode.win == 3 && GameMode.map == 100) {
            bl_completed = 1;
            menu = 8;
        } else if (GameMode.win == 3) {''')
        change(r'OSReport("GameStartMis loss Continue stage=%d\n", IveSave[0].next_stage);',
               r'''OSReport("BLTEST LOST %d\n",GameMode.map);
            if (bot_allow_retry && !bot_retry) {
                bot_retry=1;
                OSReport("BLTEST RETRY %d\n",GameMode.map);
            } else if (bot_continuous) {
                OSReport("BLTEST STOP %d\n",GameMode.map);
                bl_completed=1;
                menu=8;
            } else if (GameMode.game_type == 4) {
                bot_retry=0;
                // Start another scenario after recording the real loss.
                GameMode.map = ++IveSave[0].stage;
                IveSave[0].next_stage = GameMode.map;
                menu = 101;
            }''')
        # A lost mission 18 may not set the rating used by its two script jumps.
        # Select the following test scenario explicitly instead of running a blank map.
        change("            menufncStoryMode01();", r'''            if (!bot_continuous && !PORT_IS_BL_CAMPAIGN && GameMode.map == 19) {
                int next = bl_path[-1]=='1' ? 47 : 37;
                OSReport("BLTEST SELECT 19 -> %d\n", next);
                GameMode.map = IveSave[0].stage = IveSave[0].next_stage = next;
            }
            menufncStoryMode01();''')
        if DETOUR:
            change('    ttlMenuLoadZoid();\n            /* fall through */', r'''    if (GameMode.map != 57 && GameMode.map != 67 && GameMode.map != 45) {
                OSReport("BLTEST SKIP %d\n",GameMode.map);
                GameMode.map = ++IveSave[0].stage;
                IveSave[0].next_stage = GameMode.map;
                menu = 101;
                break;
            }
            ttlMenuLoadZoid();
            /* fall through */''')
    elif src.name == "main_unit_vs3_a.cpp":
        change("s32 calcEndMission_vs3(void)\n{", PILOT + "\ns32 calcEndMission_vs3(void)\n{")
        if DETOUR:
            change("    return target;", NAV + "\n    return target;")
    elif src.name == "camera_vs3_b.cpp":
        s = 'extern "C" { int probe_goal(float*,float*,int*,float*,int*,int*); extern int bl_frames, bot_retry; }\n' + s
        change("        index = camera->target_index;", PAD + "\n        index = camera->target_index;")
    elif src.name == "zoid_vs3_a.cpp":
        s += r'''
extern "C" int probe_score(int id, int alternate)
{
    const auto &data=Tea_zoiddat[id];
    if (!alternate) return data.health;
    int power=0;
    for (int damage : data.attack_damage)
        if (damage>power) power=damage;
    return data.health + data.armor*8 + power*6;
}
'''
    elif src.name == "s_grd.cpp":
        change('s32 grdObjAlive(s32 type)\n{', '''float *probe_object(int index, int type)
{
    GObj3 &o = obj[index];
    return o.joint && o.slot == type && o.anim != 2 ? o.pos : 0;
}
s32 grdObjAlive(s32 type)
{''')
    elif src.name == "sdk_vi.c":
        change("1200000ll", "6000000ll")
    elif src.name == "main_unit_vs3_loop.cpp":
        s = 'extern "C" { extern int bot_draw[100]; }\n' + s
        normal = "(GameMode.map < 100 && bot_draw[GameMode.map])"
        change("if (VIGetRetraceCount() - last < 2)", f"if ((gameEndF || {normal}) && VIGetRetraceCount() - last < 2)")
        draw = "now - last < (paced ? 1u : 2u) || draw != 0"
        change(f"if ({draw})", f"if ({normal} ? ({draw}) : (gameStartF || gameEndF || vsyncN % 90 == 0))")
    elif src.name == "closeLoop.c":
        change('if (((PadStateVS3 *)sPad1)->pressed_start != 0)', 'if (strNextTm > 10 || ((PadStateVS3 *)sPad1)->pressed_start != 0)')
    return s.encode("latin1")


def check_portrait_fades(log, runs):
    """Check every previously blocked row and the end of its scene on each pass."""
    import re
    import struct
    targets = (9, 10, 12, 34, 37)
    completed = dict.fromkeys(targets, 0)
    sections = re.split(rb"BLTEST SCRIPT (\d+)\r?\n", log.read_bytes())
    for number, block in zip(sections[1::2], sections[2::2]):
        stage = int(number)
        if stage not in completed:
            continue
        source = DATA / f"etc/demo/demo_{stage:03d}.bin"
        rows = list(struct.iter_unpack("<11h", source.read_bytes()))
        required = {i for i, row in enumerate(rows) if row[0] >= 0 and
                    (row[2] in (4, 5) or row[4] in (4, 5))}
        required.add(len(rows) - 1)
        actual = set(map(int, re.findall(rb"demo no=(\d+) mode=", block)))
        if required <= actual:
            completed[stage] += 1
    if runs != 2 or any(count != runs for count in completed.values()):
        raise ValueError(f"Incomplete dialogue coverage {completed}")
    return f"Guiones con transiciones verificadas en ambos recorridos {list(targets)}"


def report(path):
    """Count only victories returned by the engine after actual input ticks."""
    import csv
    import re
    rows = []
    saves = []
    warnings = []
    streak = []
    longest = {}
    route = state = attempt = None
    started = finished = 0
    written = loaded = False
    valid = True
    with path.open() as f:
        for line in f:
            event = line.strip()
            if not event:
                continue
            tag, _, detail = event.partition(" ")
            if tag in {"START", "SELECT", "SKIP", "LOST", "STOP"}:
                streak = []
            if tag == "TITLE":
                finished += 1
            elif tag == "START":
                started += 1
                route = detail
                valid = True
                state = None
                written = loaded = False
            elif tag in {"STALL", "SELECT", "STOP", "RETRY", "FAIL"}:
                warnings.append(f"{route} {event}")
            elif tag == "STATE":
                state = detail
            elif tag == "WRITE":
                # The save menu returns zero on exit. Check the actual slot and payload.
                written = detail == "0"
            elif tag == "LOAD":
                loaded = bool(int(detail.split("=")[1], 16) & (16 if route.startswith("V") else 256))
            elif tag == "RESTORED":
                valid = written and loaded and state == detail
                saves.append((route, detail, valid))
                written = loaded = False
            elif not valid:
                continue
            elif tag == "TICK":
                stage = int(detail.split()[0])
                # Older traces named both health samples hp. Keep the player's first value.
                detail = re.sub(r"(enemy=-?\d+) hp=", r"\1 enemy_hp=", detail)
                fields = dict(re.findall(r"(\w+)=(-?\d+)", detail))
                if fields["t"] == "1":
                    if attempt is not None:
                        raise ValueError("Missing battle result")
                    attempt = (route, stage, fields["kind"], fields["model"], fields["hp"])
                last = fields
            elif tag == "RETURN" and not detail.startswith("100 "):
                stage, result = detail.split()
                if not attempt or int(stage) != attempt[1]:
                    raise ValueError(f"Unmatched result {event}")
                outcome = {"win=2": "victoria", "win=3": "derrota"}.get(result, "sin confirmar")
                if outcome == "victoria":
                    streak.append(int(stage))
                    if len(streak)>len(longest.get(route, [])):
                        longest[route]=streak.copy()
                else:
                    streak=[]
                rows.append((*attempt, outcome, last["t"], last["hp"], last["kills"], last["d"]))
                attempt = None
    with path.with_name("combates.csv").open("w", newline="", encoding="utf-8-sig") as f:
        writer = csv.writer(f)
        writer.writerow(["ruta", "mision", "objetivo", "zoid", "hp_inicial", "resultado",
                         "ultimo_tick_muestreado", "hp_muestra", "bajas_muestra", "distancia_muestra"])
        writer.writerows(rows)
    lines = ["Solo se cuentan resultados del motor con entradas de mando registradas.",
             "Las cifras agregan intentos. Una selección manual interrumpe la racha.", ""]
    for label, prefix in [("República", "0"), ("Imperio", "1"), ("VS III", "V")]:
        runs = [r for r in rows if r[0].startswith(prefix)]
        if not runs:
            continue
        stages = {r[1] for r in runs}
        wins = {r[1] for r in runs if r[5] == "victoria"}
        lines.extend([label, f"{len(runs)} intentos en {len(stages)} misiones",
                      f"Victorias confirmadas ({len(wins)}) {sorted(wins)}",
                      f"Sin victoria confirmada {sorted(stages-wins)}", ""])
    lines.extend(f"{r} mejor racha sin selección manual {seq}" for r, seq in longest.items())
    lines.append("Guardados y cargas desde el título")
    lines.extend(f"{r} {'OK' if ok else 'REVISAR'} {data}" for r, data, ok in saves)
    lines.extend(warnings)
    if BRANCH:
        lines.append(check_portrait_fades(path.with_name("game.log"), finished))
        if sum(ok and " stage=17 " in data for _, data, ok in saves) != 2:
            raise ValueError("Expected two successful stage 17 reloads")
    lines.append("Tras una derrota solo RETRY continúa la misma partida. STOP indica una ruta interrumpida.")
    if any(" STOP " in warning for warning in warnings):
        lines.append("La prueba continua no completó todas las rutas.")
    if started != finished:
        lines.append(f"Recorridos finalizados {finished}/{started}")
    if attempt:
        lines.append(f"Intento pendiente {attempt[:2]}")
    summary = "\n".join(lines) + "\n"
    path.with_name("informe.txt").write_text(summary, encoding="utf-8")
    print(summary)
    # The exit code tracks recording integrity. Individual gameplay results are in the report.
    return bool(rows and (saves or DETOUR) and all(ok for _, _, ok in saves)
                and not any(" STALL " in warning or " FAIL " in warning for warning in warnings)
                and not attempt and started == finished)


def play(routes, installed_mods=False):
    (ROOT.parent / "perf-scratch").mkdir(exist_ok=True)
    work = Path(tempfile.mkdtemp(prefix="mission-live-", dir=ROOT.parent / "perf-scratch"))
    print(work, flush=True)
    (work / "save/card_a").mkdir(parents=True)
    (work / "paint").mkdir()
    config = "[video]\nmenu_scene = 1\n"
    if not installed_mods:
        (work / "mods").mkdir()
        config = f"[files]\nmods_dir = {work / 'mods'}\n" + config
    (work / "config.ini").write_text(config)
    env = dict(os.environ, ZOIDS_BL_TEST=routes, ZOIDS_MENU_SCENE="1", ZOIDS_PAINT_SAVE_DIR=str(work / "paint"))
    for key, enabled in (("ZOIDS_BOT_EXTRA_FINAL", args.extra_final), ("ZOIDS_BOT_RETRY", args.retry), ("ZOIDS_BOT_CONTINUOUS", args.continuous)):
        env.pop(key, None)
        if enabled:
            env[key]="1"
    for key, items in (("ZOIDS_BOT_INCLUDE", args.missions), ("ZOIDS_BOT_DRAW", args.normal_draw)):
        env.pop(key, None)
        if items:
            env[key] = "".join("1" if i in items else "0" for i in range(100))
    cmd = [EXE, "--game", "vs3", "--disc", DATA,
           "--save", work / "save", "--config", work / "config.ini", "--mute",
           "--skip-movies", "--direct", "--headless", "--no-fsr-fg", "--input", "A@30/8"]
    log = work / "game.log"
    remaining = routes.split(",")
    with log.open("wb") as out, log.open("rb") as reader, (work / "events.txt").open("w") as events:
        proc = subprocess.Popen(cmd, cwd=BUILD, env=env, stdout=out, stderr=subprocess.STDOUT)
        deadline = time.monotonic() + 60
        pending = b""
        try:
            while time.monotonic() < deadline:
                lines = (pending + reader.read()).split(b"\n")
                pending = lines.pop()
                for line in lines:
                    if b"BLTEST " not in line:
                        continue
                    event = line.split(b"BLTEST ")[1].decode(errors="replace").strip()
                    print(event, file=events, flush=True)
                    if not event.startswith("TICK "):
                        print(event, flush=True)
                    deadline = time.monotonic() + 60
                    if event == "WRITE 1":
                        raise SystemExit("Save skipped. Check mod protection in game.log")
                    if event.startswith("STATE "):
                        state = event[6:]
                    if event.startswith("RESTORED ") and state != event[9:]:
                        print("MISMATCH " + state, file=events, flush=True)
                        raise SystemExit("Restored state differs from FARM")
                    if event.startswith(("FAIL", "STALL")):
                        raise SystemExit(event)
                    if event == "TITLE":
                        remaining.pop(0)
                        if not remaining:
                            if not report(work / "events.txt"):
                                raise SystemExit("Incomplete records or save mismatch")
                            return
                if proc.poll() is not None:
                    raise SystemExit(f"exit {proc.returncode}")
                time.sleep(.2)
            raise SystemExit("no progress")
        finally:
            if proc.poll() is None:
                proc.kill()
            proc.wait()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--missions", nargs="+", type=int, help="Restrict scenario coverage to the given mission IDs")
    parser.add_argument("--normal-draw", nargs="+", type=int, help="Use original draw cadence for these missions")
    parser.add_argument("--extra-final", action="store_true", help="Test VS III 60 independently at the 39 branch")
    parser.add_argument("--retry", action="store_true")
    parser.add_argument("--continuous", action="store_true")
    parser.add_argument("--installed-mods", action="store_true",
                        help="Use the installed mods folder with scratch cards and default save protection")
    parser.add_argument("--branch", action="store_true", help="Focused VS III replay V100,V100 including post-16 saves and a separate mission 60 test")
    parser.add_argument("--detour", action="store_true", help="Test only the Empire navigation missions with a waypoint route")
    group = parser.add_mutually_exclusive_group(required=True)
    group.add_argument("--report", type=Path, metavar="EVENTS")
    group.add_argument("--build", action="store_true")
    group.add_argument("--routes", help="Comma-separated country or V and three binary decisions")
    parser.add_argument("--build-dir", type=Path, default=BUILD)
    parser.add_argument("--data", type=Path, default=DATA)
    args = parser.parse_args()
    BUILD = base.BUILD = args.build_dir.resolve()
    DATA = args.data.resolve()
    EXE = BUILD / EXE.name
    if any(i not in range(100) for i in (args.missions or []) + (args.normal_draw or [])):
        parser.error("Expected mission IDs in 0..99")
    if args.missions and (args.branch or args.detour):
        parser.error("--missions requires the normal build")
    if args.continuous and (args.branch or args.detour or args.extra_final or args.missions):
        parser.error("Continuous runs cannot select scenarios")
    BRANCH = args.branch
    if BRANCH:
        if args.detour or args.routes and args.routes != "V100,V100":
            parser.error("--branch requires V100,V100")
        EXE = BUILD / "campaign_branch.exe"
    DETOUR = args.detour
    if DETOUR:
        EXE = BUILD / "campaign_navigation.exe"
    if DETOUR and args.routes and any(not r.startswith("1") for r in args.routes.split(",")):
        parser.error("--detour requires Empire routes")
    if args.report:
        if not report(args.report):
            raise SystemExit("Incomplete records or save mismatch")
    elif args.build:
        base.build(PROBES, instrument, EXE)
    else:
        import re
        if not all(re.fullmatch("[01V][01]{3}", r) for r in args.routes.split(",")):
            parser.error("Use e.g. 1000,1111,0000,0111,V100,V011")
        play(args.routes, args.installed_mods)
