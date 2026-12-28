// A match: two bodies, the same rules, best of three rounds.
// It owns the rounds, the clock, thrown things in the air, and the record of what
// happened. It knows nothing about pixels.

import { RULES, WORLD, WEAPONS, CLASSES, CAM, UNARMED, STORM, BRAMBLE, ANODOS, GRAPPLE, GROUND, BODY } from './config.js';
import { Fighter, resolve, seg_dist } from './body.js';
import { Brain } from './brain.js';
import { ANCHORS, anchor_of, grab_point, world_point } from './anchor.js';
import { Dynamics, BodyContact, Grip } from './dynamics.js';

export class Match {
  constructor(clsA, clsB, stage, { level = 1, player_side = 0, rounds = RULES.rounds_to_win, time = RULES.round_time, bare = false } = {}) {
    this.clsA = clsA;
    this.clsB = clsB;
    this.stage = stage;
    this.level = level;
    this.player_side = player_side;   // −1 for a headless AI-vs-AI match
    this.rounds_to_win = rounds;
    this.round_time = time;
    // BARE: no weapons in the fight at all — the belts are stripped, the wings
    // come off with them (they are loadout entries), and what is left is two
    // bodies, their own reach, and the grapple. Trinkets are not weapons and
    // stay: the seed, the mirror, the beads are the class's own kit.
    this.bare = bare;

    this.brains = [new Brain(level), new Brain(level)];
    if (player_side === 0) this.brains[0] = null;
    if (player_side === 1) this.brains[1] = null;

    this.wins = [0, 0];
    this.round = 1;
    this.state = 'fight';
    this.end_t = 0;
    this.match_over = false;
    this.winner = null;
    this.events = [];
    this.loose = [];   // steel on the ground: thrown, or struck out of a hand
    this.stats = { strikes: [0, 0], cams: 0, shot_cams: 0, storm_returns: 0, reversals: 0, shots: 0, ranged_hits: 0, novas: 0, throws: 0, grapples: 0, grapple_throws: 0 };
    this.grapple_t = 0;   // how long the current hold has lasted
    this.frame = 0;       // whose body moves and swings first: it alternates

    // ONE WORLD FOR THE WHOLE RING. Both bodies are matter in the same solve:
    // the contacts between them are the bodies touching, the holds are grips
    // in the same constraint set, and the match steps the world once a frame
    // after both bodies' programs have spoken.
    this.world = new Dynamics({ gravity: WORLD.gravity });

    this.setup_round();
  }

  setup_round() {
    // far enough apart that the opening decision is a real one: archers need
    // distance they have not been given yet
    this.a = new Fighter({ cls: this.clsA, x: -1.55, facing: 1, driven: true, world: this.world });
    this.b = new Fighter({ cls: this.clsB, x: 1.55, facing: -1, driven: true, world: this.world });
    if (this.bare) {
      for (const f of [this.a, this.b]) {
        f.slots = [];
        f.shield_slot = -1;          // no board: the slot index names nothing
        f.hold = [{ slot: -1, state: 'free' }, { slot: -1, state: 'free' }];
        f.want_slot = -1;
        f.off_want = null;
        f.no_grip = false;
        f.bare = true;                              // the body itself is the weapon rack
        // THE WINGS ARE LIMBS, NOT LOADOUT. David's word: the wings are limbs of
        // their own, so the buffet — the wing's own metre and a half of strike —
        // flies on the bare frame with everything else the body does, and the
        // Pythian lift with it. The belt still comes off; the back does not.
        for (const h of f.hands) h.weapon = null;   // the hand reads UNARMED
        // THE AURAS STAY. A real grappling-only match would still have the
        // auras: only the steel comes off the body, not what the body IS.
        // Persephone's pomegranate fights on its own clock — the seed's vines
        // lash and her wall stands and heals — and that is aura behavior,
        // part of the fighter, not a belt slot. The trinkets that only touch
        // steel (the mirror's bind, the beads, the crown's break) stay home
        // because there is no steel for them to meet.
      }
    }
    this.shots = [];
    this.walls = [];
    this.timer = this.round_time;
    this.state = 'fight';
    this.end_t = 0;
    this.last_hit = null;
    this.grapple_t = 0;
    for (const b of this.brains) if (b) b.reset();
  }

  get fighters() { return [this.a, this.b]; }

  // demo / test only: hand side 0 to a brain so a match can be watched end to end
  autoplay(level = this.level) {
    this.player_side = -1;
    this.brains[0] = new Brain(level);
    if (!this.brains[1]) this.brains[1] = new Brain(level);
    for (const b of this.brains) if (b) b.reset();
  }

  step(dt, player_axes = null) {
    if (this.state === 'done') return;

    if (this.state === 'round_end') {
      this.end_t -= dt;
      if (this.end_t <= 0) {
        if (this.match_over) this.state = 'done';
        else { this.round++; this.setup_round(); }
      }
      return;
    }

    this.timer = Math.max(0, this.timer - dt);

    // AN ARROW IS A LINE YOU CAN SEE COMING. The cam rules already let any weapon take
    // a shot — a slung arrow that arrives inside a blade's air is cut and the shooter
    // loses the initiative — but a brain can only take a line it knows about. The
    // nearest hostile shot still closing is published on the body, and the reflex in
    // brain.js is what chooses to answer it.
    for (const f of this.fighters) {
      let nearest = null;
      for (const p of this.shots) {
        if (!p || p.life <= 0 || p.owner === f) continue;
        const gap = Math.abs(p.x - f.x);
        const closing = Math.sign(p.vx) === Math.sign(f.x - p.x) || gap < 0.3;
        if (!closing) continue;
        const t = gap / (Math.abs(p.vx) || 30);
        if (!nearest || t < nearest.t) nearest = { t, x: p.x, y: p.y, lane: p.lane || 0 };
      }
      f.incoming = nearest;
    }

    const QUIET = this.brains[0] === null && this.brains[1] === null;
    const aa = QUIET ? { x: 0, y: 0, sx: 0, yaw: 0 } : this.player_side === 0 && player_axes ? player_axes : this.brains[0].axes(this.a, this.b, dt);
    const ab = QUIET ? { x: 0, y: 0, sx: 0, yaw: 0 } : this.player_side === 1 && player_axes ? player_axes : this.brains[1].axes(this.b, this.a, dt);

    // WHO MOVES FIRST IS A TIE-BREAK, SO IT ALTERNATES. Both axis sets are read
    // before either body moves, but the body that updates second sees the other one
    // already moved this frame — a small advantage that, applied to every frame of
    // every match, is one side of the ring getting a head start on footwork and on
    // the frame a tip arrives. A mirror is where that shows up: identical bodies,
    // identical brains, and side 0 winning 100–0. The ring takes turns instead.
    this.frame++;
    if (this.frame & 1) {
      this.b.update(ab, this.a);
      this.a.update(aa, this.b);
    } else {
      this.a.update(aa, this.b);
      this.b.update(ab, this.a);
    }

    // Persephone plants the pomegranate: a wall she is not carrying, which she
    // walks through and everyone else has to cut down
    for (const f of this.fighters) {
      if (f.want_wall) { f.want_wall = false; this.plant_wall(f); }
    }

    // THE HAND ON THE BODY. The same physics a cut runs on — a reach, a line, a
    // bind — but the line it wins is leverage rather than tissue: the stronger hold
    // walks the other body off its base, and a hold that fills throws it.
    this.grapple_step(dt);

    // where a wall stands, and whose it is. The whip reads this: while the bramble
    // is up the lash is thrown from it, not from the shoulder.
    for (const f of this.fighters) { f.wall_x = null; f.wall_hp = null; f.wall_max = null; f.wall_chain = 0; }
    // WHOSE SEASON IT IS. The seed one body has open is felt across the ring: her
    // winter is his shorter stride and her longest night is his lighter hand, so
    // each body is told what the other one is holding.
    this.a.anodos_foe = this.b.anodos;
    this.b.anodos_foe = this.a.anodos;
    for (const w of this.walls) {
      w.owner.wall_x = w.x;
      w.owner.wall_hp = w.hp;
      w.owner.wall_max = w.max;
      w.t = (w.t || 0) + dt;           // the wall's own clock: the chain window reads it
      // SPRING. The second seed is the bramble's own season: it grows back the health
      // he has already taken out of it, up to what it was planted with.
      // A wall already at nothing is dead, not regrowing: spring brings a bramble
      // back, it does not raise one his last cut has taken.
      if (w.owner.anodos === 2 && w.hp > 0) w.hp = Math.min(w.max, w.hp + ANODOS.regen * dt);
      // how deep into a string the wall already is, while it is still live: the brain
      // burns on this, because his next blow is the one that takes the seed for good
      w.owner.wall_chain = w.chain && w.t - w.chain.at <= BRAMBLE.chain_window
        ? w.chain.hits : 0;
    }

    for (const w of this.walls) {
      for (const f of this.fighters) {
        const mine = w.owner === f;
        for (let i = 0; i < 2; i++) {
          const h = f.hands[i];
          if (h.phase !== 'extend' || h.hasHit) continue;
          const wd = WEAPONS[h.weapon] || UNARMED;
          // her scepter swings through her wall the way she walks through it
          if (!mine && wd.wall_pierce) continue;
          const tip = f.tip_now(h);
          if (Math.abs(tip.x - w.x) >= 0.28) continue;
          // HER OWN BRAMBLE ONLY TAKES A CUT SHE MEANT, AND ONLY FROM THE TWO HANDS
          // THAT HAVE BUSINESS WITH IT. A hedge grows at an arm's length from the body
          // that planted it, so every line she threw at an enemy beyond it used to be
          // eaten by her own wall. The sickle is the bank and the torch is the fire;
          // the rod passes through, the whip is her own arm, and everything else she
          // throws passes through because she walks through it too.
          if (mine && !wd.burn && !(f.wall_cut_intent && wd.wall_bank)) continue;
          h.hasHit = true;
          if (!mine) {
            const raw = (wd.power || 0) * (h.power || 1) * 0.8;
            // the string lands heavier the longer it runs, and what it took is what
            // comes back through the wall when the last of it breaks
            w.hp -= this.wall_struck(w, f, raw);
          } else {
            this.bramble_cut(w, f, wd);
          }
        }
        // a wall is between two bodies, and it is only in the way of one of them
        if (!mine && Math.abs(f.x - w.x) < 0.34) {
          const side = Math.sign(f.x - w.x) || 1;
          f.x = w.x + side * 0.34;
        }
      }

      // THE BRAMBLE'S OWN LINE. A standing wall grows vines, and they lash the body
      // standing at it on the wall's own clock. No hand of hers is on this: that is
      // the dual wield — the hedge keeps the near body busy while she works with a
      // weapon in her own hands. She is never a target of her own bramble, and a
      // grapple is the one place the vines stay out of.
      const foe = w.owner === this.a ? this.b : this.a;
      // THE HEDGE SCALES WITH ITS LIFE. All of a bramble's numbers are read off its
      // own bar: a whole wall lashes soonest, furthest and hardest; every point it
      // has lost makes the lash a little later, a little shorter and a little weaker.
      const life = w.max > 0 ? Math.max(0, Math.min(1, w.hp / w.max)) : 0;
      const v_reach = BRAMBLE.vine.reach_low + (BRAMBLE.vine.reach - BRAMBLE.vine.reach_low) * life;
      const v_every = BRAMBLE.vine.every_low + (BRAMBLE.vine.every - BRAMBLE.vine.every_low) * life;
      const v_power = BRAMBLE.vine.power_low + (BRAMBLE.vine.power - BRAMBLE.vine.power_low) * life;
      const at_wall = w.hp > 0 && !foe.ko && !foe.grapple && !foe.grappled_by
        && Math.abs(foe.x - w.x) <= BRAMBLE.vine.reach && foe.lane_gap(w.owner) < 0.6;
      if (at_wall) {
        w.vine_cd = Math.max(0, (w.vine_cd || 0) - dt);
        if (!(w.vine_wind > 0) && w.vine_cd <= 0) w.vine_wind = BRAMBLE.vine.windup;
        if (w.vine_wind > 0) {
          w.vine_wind -= dt;
          if (w.vine_wind <= 0) {
            w.vine_wind = 0;
            const still = !foe.ko && Math.abs(foe.x - w.x) <= v_reach
              && foe.lane_gap(w.owner) < 0.6 && foe.cc_free <= 0;
            if (still) {
              const landed = foe.take_hit({
                power: v_power, dir: Math.sign(foe.x - w.x) || 1,
                stun: BRAMBLE.vine.stun, cut: 'mid', cc: 'vine', from: w.owner, chain: false,
              });
              w.vine_cd = v_every;
              w.vine_reach = v_reach;
              this.events.push({ type: 'wall_vine', wall: w, hit: landed, power: v_power, reach: v_reach });
            } else w.vine_cd = 0.35;   // the body stepped out of the growth
          }
        }
      } else w.vine_wind = 0;
    }
    // A WALL DOES NOT EXPIRE, AND THERE IS EXACTLY ONE WAY BACK. It stands until it
    // is taken down; the torch is the only thing that turns it back into a seed.
    // Everything else that takes a wall to nothing — somebody's steel, or her own
    // sickle spending it drop by drop — kills it for good, and the pomegranate goes
    // with it. That is the whole risk of the bank: the wall is food until the cut
    // that ends it, and the difference between eating it down and drawing a torch
    // on time is the difference between a wall she still owns and one she does not.
    this.walls = this.walls.filter((w) => {
      if (w.hp > 0) return true;
      const seed = w.owner.trinkets.pomegranate;
      if (w.burned) {
        if (seed) seed.spent = false;      // the torch: the seed is hers again
        this.events.push({ type: 'wall_gone', wall: w });
      } else {
        w.owner.wall_lost = true;          // dead: the seed is gone for the rest of the round
        if (seed) seed.spent = true;
        this.events.push({ type: 'wall_down', wall: w, by: w.drained ? 'own' : 'foe' });
        // THE CHAIN COMES HOME. A wall he cut down was holding a run of his blows, and
        // the last of that run is what took it: the broken bramble conducts the string
        // onto her. Her own hand killing it is already paid for with the seed, so a
        // drain transfers nothing.
        if (!w.drained && !w.owner.ko && w.chain && w.chain.hits > 0) {
          // NO CAP ON THE TRANSFER. Three blows is the length of a string, not the size
          // of it: what those blows carry is what lands, and a heavy run is a heavy run.
          const dmg = w.chain.dmg * BRAMBLE.chain_share;
          if (dmg > 0.5) {
            const dir = Math.sign(w.owner.x - w.chain.from.x) || 1;
            w.owner.take_hit({ power: dmg, dir, stun: 0, cut: 'mid', from: w.chain.from, chain: false });
            this.events.push({ type: 'wall_chain', wall: w, dmg, hits: w.chain.hits });
          }
        }
      }
      return false;
    });

    // the necklace's field, asked for this frame
    for (const f of this.fighters) {
      if (!f.want_storm) continue;
      f.want_storm = false;
      this.expand_storm(f);
    }

    // steel on the ground, and the bird that fetches it. A weapon that left a hand
    // is not destroyed: it is lying where it fell, and it can be picked back up by
    // the body that threw it or by anybody else.
    for (const f of this.fighters) {
      if (f.dropped.length) { for (const d of f.dropped) this.loose.push(d); f.dropped.length = 0; }
      f.loose_count = this.loose.length;
    }
    for (const f of this.fighters) {
      if (!f.want_eagle) continue;
      f.want_eagle = false;
      if (!this.loose.length) continue;
      const item = this.loose[0];
      const how = f.take_loose(item.id);
      if (!how) continue;
      this.loose.shift();
      if (f.trinkets.eagle) f.trinkets.eagle.spent = true;
      this.events.push({ type: 'eagle', who: f.cls.id, weapon: item.id, how });
    }

    // the sake-mist: standing inside it is a fight for the feet, nothing more. It
    // is a stagger, so it costs travel and arm speed and never the hand itself.
    for (const f of this.fighters) {
      if (f.aura !== 'mist') continue;
      const other = f === this.a ? this.b : this.a;
      if (other.ko) continue;
      if (Math.abs(other.x - f.x) <= STORM.mist_reach && other.lane_gap(f) < 0.6) {
        other.stagger = Math.max(other.stagger, STORM.mist_stagger);
      }
    }

    for (let i = 0; i < 2; i++) {
      const f = this.fighters[i];
      if (f.pending.length) {
        for (const p of f.pending) {
          this.shots.push(p);
          if (p.kind === 'pilum' || p.kind === 'blade') this.stats.throws++;
          else this.stats.shots++;
        }
        f.pending.length = 0;
      }
    }

    // attack and defence are the same movement: two committed lines that meet
    // resolve as a cam before either can land
    const cam = cam_resolve(this.a, this.b, this.shots);
    if (cam) {
      this.stats.cams++;
      if (cam.shot) this.stats.shot_cams++;
      this.stats.reversals++;
      // a shot that met a line is spent on the bind, not still flying
      if (cam.shot) cam.shot.life = 0;
      this.events.push({ type: 'cam', cam });
    }

    // AND THE SAME TURN IS TAKEN BY THE STEEL. Two cuts that land on the same frame
    // are resolved in an order, and the body resolved first has its hit counted
    // before the other's — including the stagger that decides whether the other
    // line was still travelling. Alternating the order makes a same-frame exchange
    // a tie over a match rather than a property of spawning at x = −1.55.
    const first = (this.frame & 1) ? [this.b, this.a] : [this.a, this.b];
    const hit = resolve(first[0], first[1]) || resolve(first[1], first[0]);
    if (hit) {
      this.last_hit = hit;
      const idx = hit.attacker === this.a ? 0 : 1;
      this.stats.strikes[idx]++;
      if (hit.nova) this.stats.novas++;
      this.events.push({ type: 'hit', hit });
    }

    this.update_shots(dt);

    // THE BODIES ARE MATTER IN ONE SOLVE. The frames have spoken through their
    // programs; the match refreshes the cross-body contacts (the segments that
    // actually touch), binds the live grips (a hold is a constraint, not a
    // score), steps the shared world once, and reads both bodies back. The
    // shove that used to separate overlapping pelvises is gone: two bodies that
    // run into each other are two capsule stacks, and the solver owns the
    // separation — a light body gives ground because it is lighter, the way
    // the old mass-share shove tried to approximate by hand.
    this.refresh_contacts();
    this.refresh_grips();
    this.world.step(dt);
    for (const f of this.fighters) f.physique.read();

    // THE RING IS A WALL THE MATTER STOPS AT. The clamp is on the trunk's root
    // now — the body's position IS the physique's root — and a root the clamp
    // stops loses the velocity it was carrying into the apron.
    for (const f of this.fighters) {
      const r = f.physique.root;
      if (r.x < -3.2) { r.x = -3.2; if (r.vx < 0) r.vx = 0; }
      else if (r.x > 3.2) { r.x = 3.2; if (r.vx > 0) r.vx = 0; }
    }

    if (this.a.ko || this.b.ko) this.end_round();
    else if (this.timer <= 0) this.end_round();
  }

  // ---------- the shared solve ----------------------------------------------
  // THE CONTACTS ARE THE BODIES TOUCHING. Every segment of one body against
  // every segment of the other, kept only while the capsules can still meet:
  // the feed the tissue exchange reads, the thing a slam and a pile both are.
  refresh_contacts() {
    const own = (p) => p.ownSegments();
    const A = own(this.a.physique), B = own(this.b.physique);
    const out = [];
    for (const sa of A) {
      for (const sb of B) {
        // coarse reject: two rods can only touch inside the sum of their
        // half-lengths and radii
        const dx = sb.x - sa.x, dy = sb.y - sa.y;
        const rr = (sa.len + sb.len) / 2 + sa.rad + sb.rad + 0.04;
        if (dx * dx + dy * dy > rr * rr) continue;
        out.push(new BodyContact({ a: sa, b: sb, mu: 0.4 }));
      }
    }
    this.world.bodyContacts = out;
  }

  // THE HOLD IS A CONSTRAINT. A grappled grip is a point-to-point hold between
  // the holder's hand segment and the segment the anchor names on the held
  // body: the solver owns the dragging, the pinning and the lean, and the
  // grip's own pressure readback is the hold's load on the tissue.
  refresh_grips() {
    const out = [];
    for (const f of this.fighters) {
      const g = f.grapple;
      if (!g || g.phase !== 'grip' || !g.anchor) continue;
      const other = f === this.a ? this.b : this.a;
      const bind = other.physique.bindAnchor(g.anchor);
      if (!bind) continue;
      out.push(new Grip({
        hand: f.physique.arms[g.hand].hand,
        held: bind.seg,
        local: { x: bind.local.x, y: bind.local.y },
        mu: 0.5,
      }));
    }
    this.world.grips = out;
  }

  // ---------- the grapple -----------------------------------------------------
  // The same math as a cut, aimed at a body instead of at its tissue: a reach that
  // commits one hand, a score built out of mass, footing, the hand's stability and
  // the weight the direction control is putting in, and a bind that one side wins.
  // The winner's pressure walks the loser's stance toward it; when the pressure
  // fills, the loser goes down. Two equal bodies cannot load each other and simply
  // let go, which is the deadlock the quote describes.
  release_grapple(f) {
    const g = f.grapple;
    if (g && g.held && g.held.grappled_by === f) g.held.grappled_by = null;
    f.grapple = null;
    if (f.grappled_by) {
      const h = f.grappled_by;
      if (h.grapple && h.grapple.held === f) h.grapple = null;
      f.grappled_by = null;
    }
  }
  grapple_step(dt) {
    for (const f of this.fighters) {
      if (f.grapple_broken) { this.release_grapple(f); f.grapple_broken = false; }
      if (f.grapple && (f.ko || (f.grapple.phase === 'grip' ? f.stun > (f.grapple.stun0 || 0) + 0.05 : f.stun > 0))) this.release_grapple(f);
    }
    // a reach that arrives finds a body, or finds air
    for (const f of this.fighters) {
      const g = f.grapple;
      if (!g || g.phase !== 'reach') continue;
      g.t += dt;
      // THE POINT THE HAND IS CLOSING ON, every frame of the reach: the same
      // resolve the hand lands on, so what the render draws is what the hold
      // will take
      {
        const other = f === this.a ? this.b : this.a;
        const target = named_or_nearest(f, other, g.hand);
        if (target.name) {
          const p = world_point(other, target.name);
          g.point = { name: target.name, x: p.x, y: p.y };
        } else g.point = null;
      }
      if (g.t < g.total) continue;
      const other = f === this.a ? this.b : this.a;
      // THE HAND CLOSES ON A POINT, NOT ON "A BODY". The same table the weapons hang
      // from: the hip, the back, the shoulder — whichever point the reaching hand is
      // actually near. The hold's leverage is that point, and grapple_score reads it.
      const point = named_or_nearest(f, other, g.hand);
      // the arm's reach plus the WIDTH of the point: a hip is a broad place to take
      // hold of, a shoulder is a narrow one, and that width is what the hand has to
      // find. This is the only place `grab` means anything, and it means this.
      const width = point.name ? ANCHORS[point.name].grab : 0;
      if (!other.ko && point.name && point.dist <= GRAPPLE.reach + width) {
        g.phase = 'grip'; g.t = 0; g.held = other; other.grappled_by = f;
        g.anchor = point.name;
        // the stun the hand carried INTO the grip is not the hit that broke it:
        // only a blow that ARRIVES while the hold stands shakes it loose
        g.stun0 = f.stun;
        // THE ALARM OF BEING TAKEN. The grip itself is threat: the kernel's
        // fast systems answer a body being held as they answer a blow.
        other.threat = Math.min(1.5, other.threat + 0.35);
        this.stats.grapples++;
        this.events.push({ type: 'grapple', a: f.cls.id, b: other.cls.id, at: point.name });
      } else {
        f.grapple = null;
        f.stagger = Math.max(f.stagger, 0.10);   // a hand that closes on air
        this.events.push({ type: 'grapple_miss', a: f.cls.id });
      }
    }

    const a = this.a, b = this.b;
    const ga = a.grapple && a.grapple.phase === 'grip';
    const gb = b.grapple && b.grapple.phase === 'grip';
    if (!ga && !gb) { this.grapple_t = 0; return; }
    // THE HAND STAYS WHERE THE HOLD IS: the grip's point is the other body's
    // anchor, re-read every frame so the render tracks a body being dragged
    for (const [f, other] of [[a, b], [b, a]]) {
      if (f.grapple && f.grapple.phase === 'grip' && f.grapple.anchor) {
        f.grapple.point = { name: f.grapple.anchor, ...world_point(other, f.grapple.anchor) };
        f.grapple.t += dt;   // the hold's own age: the brain reads it to know a stale ride
      }
    }
    // THE PIN GRINDS. A hold on a downed body is top control: the pinned
    // body's tissues carry the mass on them — the anchor's region strains
    // and slowly pays integrity, the pain the chemistry reads, and the
    // pressure loads the pinner's own throw faster (the mass is already
    // down). Nothing here is refereed: the pin lasts as long as the hand.
    for (const f of [a, b]) {
      const other = f === a ? b : a;
      if (f.grapple && f.grapple.phase === 'grip' && other.down > other.clock) {
        const at = f.grapple.anchor;
        const part = (at === 'skull' || at === 'jaw' || at === 'neck') ? 'head'
          : (at === 'thigh_r' || at === 'thigh_l' || at === 'thigh_in' || at === 'hip_r' || at === 'hip_l'
            || at === 'waist_r' || at === 'waist_l' || at === 'knee_r' || at === 'knee_l' || at === 'shin_r'
            || at === 'shin_l' || at === 'ankle_r' || at === 'ankle_l' || at === 'foot_r' || at === 'foot_l'
            || at === 'lumb' || at === 'glute_r' || at === 'glute_l') ? 'legs' : 'chest';
        for (const t of other.tissue.region_tissues({ part, side: 0 })) t.strain(0.6 * dt * 8);
        for (const t of other.tissue.region_tissues({ part, side: 0 })) {
          t.integrity = Math.max(0, t.integrity - GROUND.grind * dt);
          t.pain = 1;
        }
      }
    }
    // a hold that is no longer inside the arm is not a hold
    if (Math.abs(b.x - a.x) > GRAPPLE.reach + 0.45) {
      this.release_grapple(a); this.release_grapple(b); this.grapple_t = 0;
      return;
    }
    this.grapple_t += dt;
    const score = (f) => (f.grapple && f.grapple.phase === 'grip')
      ? f.grapple_score()
      : (f.grappled_by ? f.grapple_score() * GRAPPLE.held : 0);
    const d = score(a) - score(b);
    const lead = d >= 0 ? a : b;
    const lag = d >= 0 ? b : a;
    // the pressure is the DIFFERENCE between two bodies, not either one alone: two
    // equal grapplers load nothing, and the better grapple wins by the margin
    // THE BRIDGE BREAKS THE PIN. A downed body that bridges puts its own
    // mass under the hand: its score reads the bridge, and when the bridged
    // score beats the hand on it the anchor's geometry fails — the body
    // rolls out from under the hold and is simply up.
    for (const f of [a, b]) {
      const other = f === a ? b : a;
      const held = f.grapple && f.grapple.phase === 'grip' && other.grappled_by === f;
      if (held && other.down > other.clock && (other.bridge || 0) >= GROUND.escape_win) {
        const bridged = other.grapple_score() * GRAPPLE.held * (1 + other.bridge * GROUND.bridge_score);
        if (bridged > f.grapple_score()) {
          this.events.push({ type: 'escape', a: other.cls.id, b: f.cls.id, at: f.grapple.anchor });
          other.down = 0;
          this.release_grapple(f);
          other.roll_out(Math.sign(other.x - f.x) || 1, 0.2);
          this.grapple_t = 0;
          break;
        }
      }
    }
    const load = Math.abs(d) / GRAPPLE.power;
    // THE GRIP IS TISSUE, NOT A CLOCK. A hand that holds strains under the
    // hold: the isometric base of just keeping a fist closed on a moving
    // body, plus the resistance the held body puts into it (the share of the
    // score difference the held side is winning back). The strain wears the
    // grip's own bone, and a grip past its yield opens — control is lost
    // because the anchor failed, not because a timer ran out. This amends
    // the standing deadlock law (David's 2.4 s break_after): the clock stays
    // only as the safety cap for a deadlock the physics cannot resolve, and
    // the hold that DOMINATES strains least — the base isometric is what a
    // winning grip costs.
    for (const f of [a, b]) {
      // the grip heals between holds: blood remodels what a hold wore
      if (!(f.grapple && f.grapple.phase === 'grip')) {
        const hand_bone = f.tissue.bones.hand[0];
        hand_bone.integrity = Math.min(1, hand_bone.integrity + dt * 0.30);
      }
      if (f.grapple && f.grapple.phase === 'grip') {
        const other = f === a ? b : a;
        const hand_bone = f.tissue.bones.hand[grip_hand_of(f)];
        const resistance = Math.max(0, (f === a ? -d : d)) / GRAPPLE.power;
        // the isometric base barely wears the grip; the RESISTANCE wears it —
        // a held body that fights the hold is what opens a hand
        hand_bone.integrity = Math.max(0, hand_bone.integrity - dt * (0.025 + resistance * 0.22));
        if (hand_bone.integrity < 0.40) {
          this.events.push({ type: 'grip_fail', a: f.cls.id, b: other.cls.id, at: f.grapple.anchor });
          // a grip that opens costs the hand that opened: the fingers will
          // not close again for a beat, and the body is off its stance
          f.grip_cd = f.clock + 0.9;
          f.stagger = Math.max(f.stagger, 0.30);
          this.release_grapple(f);
          this.grapple_t = 0;
          break;
        }
      }
    }
    if (lead.grapple) lead.grapple.gain = (lead.grapple.gain || 0) + load * GRAPPLE.gain * dt;
    // THE STANCE GOES WHERE THE WEIGHT GOES. The losing body is walked, not
    // warped: the grip constraint is the drag now — the winner's walk pulls
    // the hand, the hand pulls the held segment, and the held body's own feet
    // have to catch it — and what the score still owns is the WEIGHT the hold
    // puts on the loser, the lean the brain reads.
    if (load > 0.05 && lag.grappled_by) {
      const dir = Math.sign(lead.x - lag.x) || 1;
      lag.weight = Math.max(-1, Math.min(1, lag.weight + dir * 0.8 * dt));
    }
    if (lead.grapple && lead.grapple.gain >= 1) {
      this.throw_grapple(lead, lag);
      this.grapple_t = 0;
      return;
    }
    // A DEADLOCK IS A BROKEN HOLD. Two even bodies, or a held body out-pushing the
    // hand on it, cannot be thrown by it: the grip lets go rather than hanging on.
    const even = Math.abs(d) < GRAPPLE.even;
    const defended = !lead.grapple;
    if ((even || defended) && this.grapple_t >= (defended ? GRAPPLE.defend_break : GRAPPLE.break_after)) {
      a.stagger = Math.max(a.stagger, 0.18);
      b.stagger = Math.max(b.stagger, 0.18);
      this.events.push({ type: 'grapple_break', a: a.cls.id, b: b.cls.id });
      this.release_grapple(a); this.release_grapple(b);
      this.grapple_t = 0;
    }
  }

  // THE SLAM. A hold that filled is a body taken off its feet: the heavier the body
  // throwing, the more of its own mass arrives with the ground.
  throw_grapple(lead, lag) {
    // the throw sends the body AWAY from the body throwing it — and it reads
    // the lever of what is actually held: a waist or a hip unloads the whole
    // slam, a shoulder adds its posture handle, a wrist or a collar steers
    // the body down more than it launches it. The old throw was one power
    // whatever the hand held.
    const dir = Math.sign(lag.x - lead.x) || -lead.facing;
    const mass = Math.max(0.8, Math.min(1.4, lead.body.mass / BODY.mass));
    const lever = lead.grapple && lead.grapple.anchor ? anchor_of(lead.grapple.anchor).lever : 1;
    const power = GRAPPLE.throw.power * mass * (0.35 + 0.65 * lever);
    lag.take_hit({
      power, dir, stun: GRAPPLE.throw.stun * (0.60 + 0.40 * lever), cut: 'grapple',
      from: lead, cc: 'grapple',
    });
    lag.stagger = Math.max(lag.stagger, GRAPPLE.throw.stagger);
    // THE SLAM LANDS THE BODY ON THE FLOOR. The roll keeps its feet only so
    // far: a thrown body owns the floor for the down window, and the fight
    // continues there — a hand on a downed body is a pin, not a clinch.
    lag.down = lag.clock + GROUND.down_time;
    // ROLLING AFTER BEING THROWN. The slam is followed by a roll the way a fall is,
    // on the same maths as a throw at oneself: the stunned body keeps its feet and
    // travels instead of lying in the stun.
    if (!lag.ko) lag.roll_out(dir, 0.34);
    // the thrower keeps the initiative the way a won bind does
    lead.reversal = CAM.reversal_window;
    this.stats.grapple_throws++;
    this.events.push({ type: 'grapple_throw', by: lead.cls.id, on: lag.cls.id, power });
    this.release_grapple(lead);
    this.release_grapple(lag);
  }

  // The necklace, resolved here because the field is not about him: everyone else
  // is rooted where they stand. A mirror already held catches it like any other
  // line and puts the root back on the body that sent it.
  expand_storm(caster) {
    const out = [];
    for (const f of this.fighters) {
      if (f === caster || f.ko) continue;
      if (f.reflect > 0) {
        f.reflect = 0;
        if (f.trinkets.yata) f.trinkets.yata.spent = true;
        if (caster.cc_free <= 0) caster.snare = Math.max(caster.snare, STORM.snare);
        out.push({ target: f.cls.id, reflected: true });
        continue;
      }
      if (f.cc_free <= 0) f.snare = Math.max(f.snare, STORM.snare);
      out.push({ target: f.cls.id, reflected: false });
    }
    this.events.push({ type: 'storm', caster: caster.cls.id, out });
    return out;
  }

  // HER OWN STEEL IN HER OWN BRAMBLE. A harvest line takes the wall's health and
  // puts it in the body that grew it; the torch takes the whole wall and puts the
  // seed back in her hand. Both are her hand, and neither is an accident.
  // WHAT THE BRAMBLE EATS, IT PASSES ON — but only when his steel is what took it.
  // Enemy hits on one wall are a *string*: every hit landing within
  // `BRAMBLE.chain_window` of the one before it is the same run, so a three-cut combo
  // is one string and three pokes a second and a half apart are three. The run is
  // what the removal rule hands her; nothing else about the wall's health matters to
  // the transfer, only the blows that ended it.
  wall_struck(w, f, raw) {
    const at = w.t || 0;
    if (!w.chain || at - w.chain.at > BRAMBLE.chain_window) {
      w.chain = { at, dmg: 0, hits: 0, from: f };
    }
    w.chain.at = at;
    w.chain.from = f;
    // A STRING IS THREE BLOWS AND THEN IT IS NOT A STRING. He can load six cuts before
    // the break; the wall carries the first three of the run and the rest are cuts on
    // a bramble that is already gone. The length is capped, the blows are not.
    if (w.chain.hits >= BRAMBLE.chain_len) {
      this.events.push({ type: 'wall_hit', wall: w, dmg: raw, chain: w.chain.hits });
      return raw;
    }
    w.chain.hits++;
    // AND EACH BLOW IN THE STRING IS HEAVIER THAN THE ONE BEFORE IT, by 1% a count, and
    // costs the body behind the wall the same 1% of its steadiness. This is the whole
    // reason a wall is not a place to hide: let him string it and every blow in the
    // string is a little worse than the last, on a wall and on her.
    const dmg = raw * (1 + BRAMBLE.chain_power * (w.chain.hits - 1));
    w.chain.dmg += dmg;
    w.owner.stagger = Math.max(w.owner.stagger, BRAMBLE.chain_stability * w.chain.hits);
    this.events.push({ type: 'wall_hit', wall: w, dmg });
    return dmg;
  }
  bramble_cut(w, f, wd) {
    if (wd.burn) {
      // THE SEED IS COLLECTED WITH WHAT THE WALL DID NOT SPEND. The lower the bramble's
      // health when the torch reaches it, the more of her own bar comes back: the wall is
      // a second pool, and burning it at the floor is how she gets the pool back. A
      // bramble burned at full health returns nothing, because nothing was spent.
      const life = w.max > 0 ? Math.max(0, Math.min(1, w.hp / w.max)) : 0;
      const back = Number.isFinite(life) ? BRAMBLE.seed_heal * (1 - life) : 0;
      w.hp = 0; w.burned = true;
      if (back > 0) {
        f.tissue.heal(back);
        f.hp = f.tissue.hp();
      }
      this.events.push({ type: 'wall_burn', wall: w, healed: +back.toFixed(2) });
      return 'burn';
    }
    // ONLY THE HOOK TAKES ITS HEALTH. The rod passes through her own bramble and the
    // whip is her own arm; the sickle is the hand that harvests, and without this the
    // 150 harvest on the scepter quietly made it a second bank.
    if (!wd.wall_bank) return null;
    const take = Math.min(w.hp, wd.harvest * BRAMBLE.drain);
    w.hp -= take;
    // Her own cut can end the wall too, and that is not a reclaim: a bramble spent to
    // nothing is dead, exactly as if he had cut the last of it, and the seed dies with
    // it. Only the torch takes a wall back. The brain's floor (`BRAMBLE.keep`) is what
    // keeps a harvest from ever reaching this.
    if (w.hp <= 0) w.drained = true;
    f.tissue.heal(take * BRAMBLE.graft);
    f.hp = f.tissue.hp();
    this.events.push({ type: 'wall_harvest', wall: w, take });
    return take;
  }

  // ONE SEED, ONE WALL. The pomegranate is spent in the planting and comes back
  // only when she takes the bramble down herself. A wall an enemy cut down is gone
  // for the rest of the round (wall_lost), so planting is a decision and not a rhythm.
  plant_wall(f) {
    const seed = f.trinkets.pomegranate;
    if (!seed || seed.spent || f.wall_lost) return false;
    if (this.walls.some((w) => w.owner === f)) return false;
    seed.spent = true;
    const x = f.x + f.facing * BRAMBLE.reach;
    this.walls.push({
      owner: f, x, hp: BRAMBLE.hp, max: BRAMBLE.hp, t: 0,
      vine_cd: 0, vine_wind: 0,   // the hedge's own line: its clock, and its growth
    });
    this.events.push({ type: 'wall', x, owner: f });
    return true;
  }

  update_shots(dt) {
    const keep = [];
    for (const p of this.shots) {
      // where it was last frame: the shot is a segment, not a point (see cam_resolve)
      p.px = p.x;
      p.py = p.y;
      const prev = { x: p.x, y: p.y };
      p.vy -= 9.81 * dt;
      p.x += p.vx * dt;
      p.y += p.vy * dt;
      p.life -= dt;

      // a shot that meets a wall stops there, which is what a wall is for
      const wall = this.walls.find((w) => w.owner !== p.owner && Math.abs(p.x - w.x) < 0.22);
      if (wall) {
        const dmg = 14;
        wall.hp -= dmg;
        this.events.push({ type: 'wall_stop', wall, dmg });
        continue;
      }

      const target = p.owner === this.a ? this.b : this.a;
      const d = Math.min(
        seg_dist(target.chest, prev, p) - 0.18,
        seg_dist(target.head, prev, p) - 0.12,
      );
      const travelling = Math.sign(p.vx) === Math.sign(target.x - p.x) || Math.abs(target.x - p.x) < 0.2;

      if (p.life > 0 && d < 0.12 && travelling) {
        // nothing in this game blocks. A projectile is a line you either cam
        // with your own attack or do not.
        // THE MIST EATS THE SHAFT. A body standing in its own cloud is not shot at
        // the same arm's length as one in clear air: the arrow arrives with half a
        // head and its root cut down. The plague is not the shaft and rides on.
        const misted = p.kind === 'arrow' && target.aura === 'mist';
        const stormed = p.kind === 'arrow' && target.aura === 'storm';
        const power = misted ? p.power * STORM.mist_arrow.power : p.power;
        // an arrow is a flinch, not a stagger: it must not lock a body out of footwork
        // a projectile is its own kind of line: arrows do not eat the diminishing
        // returns of the thrusts that came before them, and vice versa
        // A FLIGHT IS NOT A STRING. The chain counts steel that lands on the body,
        // exactly as the wall's does — an arrow is its own line and does not join a run.
        const landed = target.take_hit({ power, dir: Math.sign(p.vx) || 1, stun: 0.05 + power * 0.004, cut: 'thrust', cc: p.kind, from: p.owner, chain: false });
        // the bow's real payload is the root. A snare takes the feet and leaves the
        // hands: he can still cut you while he is pinned, he just cannot walk out.
        const snare = (WEAPONS[p.weapon] || {}).snare;
        if (landed && snare && !target.ko && target.cc_free <= 0) {
          target.snare = Math.max(target.snare, snare * (misted ? STORM.mist_arrow.snare : 1));
        }
        // the plague goes in with the point and stays after it comes out
        const plague_burnt = (misted && !STORM.mist_arrow.venom) || (stormed && !STORM.storm_arrow.venom);
        if (landed && p.venom && !target.ko && !plague_burnt) target.apply_venom(p.venom);
        // THE CHARGE COMES BACK DOWN THE SHAFT. The arrow is in the cloud's air and
        // its shaft is the wire: a body in storm that takes a point sends the
        // discharge into the archer. It is the same shock a lost bind pays, from the
        // same cloud, and it is why drawing the Kusanagi is not the same as taking
        // the cloud down.
        if (landed && stormed && !p.owner.ko) {
          p.owner.take_hit({
            power: STORM.storm_arrow.shock, dir: Math.sign(p.vx) || 1,
            stun: 0.02, cut: 'shock', from: target, chain: false,
          });
          this.stats.storm_returns++;
          this.events.push({ type: 'storm_return', shot: p, archer: p.owner, power: STORM.storm_arrow.shock });
        }
        this.stats.ranged_hits++;
        // a blade that has been thrown is on the ground when it stops
        if (p.kind !== 'arrow') this.loose.push({ id: p.weapon, x: p.x, y: 0, owner: p.owner });
        this.events.push({ type: 'shot_hit', shot: p, target, power, misted, stormed });
        this.last_hit = { attacker: p.owner, defender: target, power, cut: 'thrust', tip: { x: p.x, y: p.y }, weapon: p.weapon, ranged: true, kind: p.kind };
        continue;
      }
      if (p.y <= 0.02 || p.life <= 0 || Math.abs(p.x) > 8) {
        if (p.kind !== 'arrow') this.loose.push({ id: p.weapon, x: p.x, y: 0, owner: p.owner });
        this.events.push({ type: 'shot_miss', shot: p });
        continue;
      }
      keep.push(p);
    }
    this.shots = keep;
  }

  end_round() {
    // THE BELL TAKES THE WALL BACK TO A SEED. A bramble standing when the round ends is
    // not carried into the next one and does not stay spent: it goes back to the
    // pomegranate exactly as the torch would have left it, and the next round plants
    // again from a full seed. The pomegranate is a per-round trinket — losing the seed
    // to his steel costs her the rest of THAT round, not the match.
    for (const w of this.walls) {
      const seed = w.owner.trinkets.pomegranate;
      if (seed) seed.spent = false;
      w.owner.wall_lost = false;
      w.owner.wall_x = null;
      w.owner.wall_hp = null;
      w.owner.wall_max = null;
      w.owner.wall_chain = 0;
      this.events.push({ type: 'wall_seed', wall: w });
    }
    this.walls = [];

    const a_dead = this.a.ko, b_dead = this.b.ko;
    let winner;
    if (a_dead && !b_dead) winner = 1;
    else if (b_dead && !a_dead) winner = 0;
    // THE BELL ON LEVEL BARS IS NOT A WIN FOR THE LEFT SIDE. `hp >= hp` gave every
    // exact draw to side 0, which is a whole round handed over for standing still.
    else if (this.a.hp > this.b.hp) winner = 0;
    else if (this.b.hp > this.a.hp) winner = 1;
    else winner = Math.random() < 0.5 ? 0 : 1;

    this.wins[winner]++;
    this.state = 'round_end';
    this.end_t = RULES.round_pause;
    this.events.push({ type: 'round', winner, wins: [...this.wins], ko: a_dead || b_dead });

    if (this.wins[winner] >= this.rounds_to_win) {
      this.match_over = true;
      this.winner = winner;
      this.events.push({ type: 'match', winner, wins: [...this.wins], stats: this.stats });
    }
  }
}

// Instrumentation for tuning: how often are two blades in the same air at all,
// and how often do the lines actually come close enough to bind.
export const cam_stats = {
  checks: 0, near: 0, binds: 0, gaps: [],
  reset() { this.checks = 0; this.near = 0; this.binds = 0; this.gaps = []; },
};

// The blade a player actually sees is the drawn one: it runs from about a third
// of the way down the arm to the tip. Binding the full chest-to-tip line let cams
// fire with the blades metres apart on screen, which is a lie the eye catches.
export const BIND_GAP = 0.16;
function drawn(a, tip) {
  return { x: a.chest.x + (tip.x - a.chest.x) * 0.34, y: a.chest.y + (tip.y - a.chest.y) * 0.34 };
}

// Closest approach between the two blade lines, sampled along the first.
function blade_gap(a0, a1, b0, b1) {
  let best = Infinity;
  for (let k = 0; k <= 8; k++) {
    const t = k / 8;
    const p = { x: a0.x + (a1.x - a0.x) * t, y: a0.y + (a1.y - a0.y) * t };
    best = Math.min(best, seg_dist(p, b0, b1));
  }
  return best;
}

// Two attacking lines in the same air. The one with the better line owns it; the
// other is turned away and its movement becomes the other's reversal.
// A hand is on a line for most of its swing: committed to the windup, in the cut,
// or still travelling through its recovery. Both fighters are judged the same way
// — a bind is two lines in the same air, not a timing puzzle.
function on_line(h) {
  if (h.hasHit) return false;
  const w = WEAPONS[h.weapon] || UNARMED;
  if (h.phase === 'extend' || h.phase === 'recover') return true;
  if (h.phase === 'windup') return h.t > (w.windup || 0.1) * 0.25;
  return false;
}

// A blade is "forward" once it is past the body: a windup points the tip behind
// its owner, and two windups are not a bind.
function forward(h) {
  if (h.phase === 'extend') return true;
  if (h.phase === 'recover') return h.t < 0.14;
  return false;
}

// A loosed arrow or a thrown pilum is a line too, and a line is answered by a line.
// A weapon that meets a shaft takes it: the shot is spent on the bind and the body
// that cut it owns the initiative, exactly as it would against a blade. Any weapon
// can do it — this is the same cam test, not a shield and not a class trick — and it
// is why a bowman cannot farm a body that is already swinging at him.
// How close a shaft has to come to the drawn steel to be taken by it. This used to
// be 0.34 — sized for a POINT test, where the tolerance stood in for the frames the
// test could not see. The path is sampled now, so the tolerance can be what a bind
// actually is: the same 0.16 the blades use on each other (BIND_GAP). A shaft that
// grazes 30 cm past a recovering bow is not a cam; one that crosses the steel is.
export const SHOT_LINE = BIND_GAP;

// A LINE THAT MEETS A SHOT IS A LINE, NOT A POSE. Two things make a close arrow
// catchable, and both are the physics a blade bind already runs on.
//
// 1. The shaft is tested along the path it covered this frame. At 46 m/s an arrow
//    moves 0.38 m between frames — more than the 0.34 m line it is meant to meet —
//    so a point test steps clean over the blade. That is why the close shot, the
//    only one worth cutting, was uncatchable while slow arrows from the far wall
//    were not.
// 2. A blade past the middle of its windup is already travelling forward. A cut is
//    0.15 s of windup and an arrow from 2.4 m arrives in 0.05 s, so waiting for the
//    extend phase means the answer always starts too late to arrive.
function shot_line(h, p, defender) {
  if (!on_line(h)) return false;
  if (h.phase !== 'windup') return true;
  // A CUT STARTED AFTER THE LOOSE CANNOT MEET IT. The test is whether the edge is
  // forward by the time the shaft crosses the line — the time left in this windup
  // against the time the arrow still needs. At 2.4 m an arrow is 50 ms away and no
  // cut in the armoury is forward that fast, so a bowman in his own volley distance
  // is still unparryable; a shaft from further out, or one loosed into a swing that
  // was already going, is met. This is the doctrine, not a reflex: you own the air
  // with a line you already committed.
  const w = WEAPONS[h.weapon] || UNARMED;
  const eta = Math.abs(p.x - defender.chest.x) / (Math.abs(p.vx) || 30);
  return (w.windup || 0.1) - h.t <= eta;
}

// closest approach of this frame's travel to the blade line
function shot_gap(p, chest, tip) {
  const x0 = p.px ?? p.x;
  const y0 = p.py ?? p.y;
  let best = Infinity;
  for (let k = 0; k <= 4; k++) {
    const t = k / 4;
    best = Math.min(best, seg_dist({ x: x0 + (p.x - x0) * t, y: y0 + (p.y - y0) * t }, chest, tip));
  }
  return best;
}

// The storm discharges down the line that lost the bind, through the steel, into
// the tissue: a small dose and a flinch, never a stun. It is his own cloud, so it
// never bites the body it leaves from — losing a bind in the storm costs him
// nothing extra, which is the price of having a worse cam to begin with.
function storm_shock(winner, loser) {
  if (!winner || !loser || loser.ko) return null;
  if (winner.aura !== 'storm') return null;
  const dir = Math.sign(loser.x - winner.x) || winner.facing;
  loser.take_hit({ power: STORM.shock, dir, stun: 0.02, cut: 'shock', from: winner });
  return STORM.shock;
}

  // THE NAMED POINT. A brain that names its point takes it when the point is
  // takeable from where the hand hangs — inside the arm plus the point's own
  // width — and falls to the direction pick when it is not. Wing points name
  // only on a body that wears wings.
  function named_or_nearest(f, other, hand) {
    const want = f.want_anchor;
    if (want && ANCHORS[want] && (!ANCHORS[want].wing || other.wings)) {
      const p = world_point(other, want);
      const dist = Math.hypot(p.x - (f.x + (f.facing < 0 ? -1 : 1) * 0.18), p.y - ((f.lift || 0) + (f.hip_h ?? 0.94) - (f.crouch || 0) + 0.20));
      if (dist <= GRAPPLE.reach + ANCHORS[want].grab) return { name: want, dist };
    }
    return grab_point(f, other, hand, f.reach_dir, GRAPPLE.reach);
  }

// WHICH HAND HOLDS. The grapple records its own hand; the grip's tissue is
// that hand's bones.
function grip_hand_of(f) {
  return f.grapple && f.grapple.hand === 1 ? 1 : 0;
}

export function cam_resolve(a, b, shots = []) {
  // Two bodies in different lanes, or one already rolling under the line, are not
  // in the same air: nothing binds, and a shot goes past a body that left.
  if (a.rolling || b.rolling) return null;
  if (a.lane_gap(b) > 0.5) return null;
  for (const p of shots) {
    if (!p || p.life <= 0) continue;
    const shooter = p.owner;
    const defender = shooter === a ? b : a;
    if (!shooter || !defender) continue;
    for (const h of defender.limbs) {
      if (!shot_line(h, p, defender)) continue;
      const tip = defender.tip_now(h);
      // THE STEEL MEETS THE SHAFT, NOT THE BODY. Testing chest-to-tip made every
      // committed swing a shield: the line ran back through the arm and the chest,
      // so an arrow aimed at the body was always within the line. The bind is on the
      // drawn steel, exactly as a blade on blade is (see `drawn` above) — an arrow at
      // the chest only meets a tip that is actually across its path.
      const gap = shot_gap(p, drawn(defender, tip), tip);
      if (gap > SHOT_LINE) continue;
      h.phase = 'recover';
      h.t = 0;
      h.hasHit = true;
      h.bound = (defender.clock + CAM.reversal_window) || null;
      defender.cammed = 1;
      // THE WEAPON TAKES THE ARROW, NOT THE OTHER WAY AROUND. This used to hand the
      // cam to the shooter — a cut that met a shaft was turned and the bowman kept the
      // initiative — which made cutting at an arrow strictly worse than letting it
      // land. The bind is the bind: the line that meets the shot owns it, the arrow is
      // spent, and the body that spent its cut on the air gets the reversal for it.
      const shock = storm_shock(defender, shooter);
      defender.reversal = CAM.reversal_window;
      defender.cams++;
      defender.last_ability = 'cam';
      shooter.stagger = Math.max(shooter.stagger, 0.08);
      cam_stats.binds++;
      return {
        winner: defender, loser: shooter, at: { x: p.x, y: p.y },
        cut: 'shot', turned: h.cut, shot: p, kind: p.kind, shock, gap,
      };
    }
  }

  for (const ha of a.limbs) {
    if (!on_line(ha)) continue;
    for (const hb of b.limbs) {
      if (!on_line(hb)) continue;
      if (!forward(ha) && !forward(hb)) continue;
      const ta = a.tip_now(ha);
      const tb = b.tip_now(hb);
      // two blades meet if the drawn steel crosses, not if the tips happen to touch
      const gap = blade_gap(drawn(a, ta), ta, drawn(b, tb), tb);
      cam_stats.checks++;
      if (cam_stats.gaps.length < 400) cam_stats.gaps.push(+gap.toFixed(3));
      if (gap > BIND_GAP) { cam_stats.near++; continue; }

      const sa = a.cam_score(ha);
      const sb = b.cam_score(hb);
      // AN EVEN BIND IS NOT SIDE 0'S BIND. `sa >= sb` handed every tie to the body
      // that spawned on the left, and a mirror match is nothing but even binds —
      // 2039 cams in one 70 s jupiter mirror, every one of them a coin tossed onto
      // the same face. Equal steel is settled by the ring's coin.
      let a_wins = sa > sb ? true : sa < sb ? false : Math.random() < 0.5;
      // THE ORACLE AT DELPHI. He has already seen this line: the bind he called is
      // the bind he wins, whichever steel is better on the day. Spent on the bind;
      // two oracles on the same air cancel and the steel decides again.
      if (a.foresaw > 0 && b.foresaw > 0) { a.foresaw = 0; b.foresaw = 0; }
      else if (a.foresaw > 0) { a.foresaw = 0; a_wins = true; }
      else if (b.foresaw > 0) { b.foresaw = 0; a_wins = false; }
      const win_h = a_wins ? ha : hb;
      const lose_h = a_wins ? hb : ha;
      const winner = a_wins ? a : b;
      const loser = a_wins ? b : a;

      lose_h.phase = 'recover';
      lose_h.t = 0;
      lose_h.hasHit = true;        // a turned blade cannot also land
      loser.cammed = 1;
      loser.stagger = Math.max(loser.stagger, 0.10);
      winner.reversal = CAM.reversal_window;
      winner.cams++;
      winner.last_ability = 'cam';
      cam_stats.binds++;
      const shock = storm_shock(winner, loser);
      // THE CONTACT STOPS BOTH STEELS. The loser is turned (its recovery
      // pulls home from the contact); the winner keeps the initiative, and
      // its cut is held on the contact point through the reversal window —
      // the bind is a contact, not a pass-through.
      win_h.bound = (a.clock + CAM.reversal_window) || null;
      lose_h.bound = (b.clock + CAM.reversal_window) || null;
      return { winner, loser, at: { x: (ta.x + tb.x) / 2, y: (ta.y + tb.y) / 2 }, sa, sb, cut: win_h.cut, turned: lose_h.cut, shock };
    }
  }
  return null;
}

// Headless resolution for bracket matches the player is not in.
export function simulate(clsA, clsB, level = 1, max_seconds = 60) {
  const m = new Match(CLASSES[clsA], CLASSES[clsB], null, { level, player_side: -1 });
  const dt = WORLD.dt;
  let t = 0;
  while (m.state !== 'done' && t < max_seconds) { m.step(dt); t += dt; }
  let side = m.winner;
  if (side === null) side = m.a.hp > m.b.hp ? 0 : m.b.hp > m.a.hp ? 1 : (Math.random() < 0.5 ? 0 : 1);
  // the bracket wants to know which class won, not which side of the ring
  return {
    winner: side === 0 ? clsA : clsB,
    side,
    hp: [+m.a.hp.toFixed(1), +m.b.hp.toFixed(1)],
    rounds: m.round,
    seconds: +t.toFixed(1),
    stats: m.stats,
  };
}
