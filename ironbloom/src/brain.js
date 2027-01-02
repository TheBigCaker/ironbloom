// The opponent. It has the same body, the same weapons, and the same footwork rules
// the player has: to move it must dump weight onto one foot and pick up the other.
// Everything it does goes through the same command object a keyboard produces.

import { WORLD, WEAPONS, UNARMED, CUTS, WING, BRAMBLE, GRAPPLE } from './config.js';
import { ANCHORS } from './anchor.js';

const REACT = [0.42, 0.24, 0.15];

const blank = () => ({
  x: 0, y: 0,
  lh: false, rh: false, lf: false, rf: false,
  lk: false, rk: false, le: false, re: false,
  next: false, sheathe: false, reset: false,
  lh_down: false, rh_down: false,
  sx: 0, roll: false, dodge: false,
  crown: false, grab: false,
  mirror: false, beads: false,
});

export class Brain {
  constructor(level = 1, opts = {}) {
    this.level = Math.max(0, Math.min(2, level));
    // the camming reflex is an option so a balance test can run the same fighter
    // with and without it
    this.reflex = opts.reflex !== false;
    this.pulse = {};
    this.reset();
  }

  reset() {
    this.t = 0;
    this.think = 0;   // plan at the bell, not a quarter second into the round
    this.pulse = {};
    this.mode = 'close';
    this.step = { phase: 'idle', t: 0 };
    this.hold_foot = -1;
    this.step_side = null;
    this.want = null;
    this.sticky = 0;
    this.last_slot = null;
    this.nova_sent = false;
    this.thrown = false;
    this.wait = 0;
    this.aim = 'mid';
    // a short weapon is a plan, not a handicap: it only works from inside the
    // other body's dead zone
    this.press = false;
    this.wall_cd = 0;
    this.swap_hold = 0;          // s before another weapon may be drawn again
    this.slip_cd = 0;            // s before the body may leave a line again
    this.slip_side = 0;          // which way it last went round a committed cut
    this.wcmd = 0;               // body-local weight command, kept out of the stick
  }

  key(name, dur = 0.07) { this.pulse[name] = this.t + dur; }
  get reacting() { return REACT[this.level]; }

  axes(self, foe, dt) {
    this.t += dt;
    this.swap_hold = Math.max(0, this.swap_hold - dt);
    // her own bramble takes her steel only when the bank or the torch asked for it:
    // the match reads this to let every other cut pass through her own hedge
    self.wall_cut_intent = this.mode === 'harvest' || this.mode === 'reclaim';
    if (this.wait > 0) this.wait -= dt;
    if (this.sticky > 0) this.sticky -= dt;
    if (self.hand_slot !== this.last_slot) {
      this.last_slot = self.hand_slot;
      // you drew it, now use it — but a bow is worth about three arrows, not the
      // whole clinch: this used to hold the archer on the bow for 1.6 s of melee
      if (self.weapon.type === 'bow') this.sticky = 0.8;
    }

    const d = foe.x - self.x;
    const dist = Math.abs(d);
    const toward = Math.sign(d) || self.facing;
    const w = self.weapon;

    this.think -= dt;
    if (this.think <= 0) {
      this.think = this.reacting + Math.random() * 0.08;
      this.decide(self, foe, dist, toward);
    }

    const a = blank();

    // ---- THE LINE, NOT THE SPACE ------------------------------------------
    // The first principle of the sword: do not fight for the space a deadly object
    // is taking. Until now the brain had no way to leave a line at all — `sx`, `roll`
    // and `dodge` exist on every body and only a keyboard ever wrote them — so every
    // exchange was two bodies standing in the same air, and an even bind was decided
    // by which spawn got the tie. Here he observes the committed line, orients to the
    // side of it he has been given, decides, and MOVES: the third principle, and the
    // only one that saves a body after the first two.
    this.slip_cd = Math.max(0, this.slip_cd - dt);
    const line = this.his_line(self, foe);
    // AND IT IS A REACTION, NOT A PREMONITION. A body answers a line it can SEE —
    // one already 60 ms into its windup — and one that will actually land on it.
    // Slipping against every windup turned both sides of a mirror into evaders who
    // never threw: 71 of 100 persephone mirrors ran the whole clock without a KO.
    if (line && this.slip_cd <= 0 && self.stun <= 0 && !self.roll && self.cc_free <= 0
        && self.hands_idle && dist <= line.reach && line.eta <= 0.22) {
      // ALIGN FROM BEHIND. The side his hands are committed to is the side he cannot
      // cover, so the body goes round that side — not away from him, which is the
      // retreat the ring's walls turn into a corner.
      const side = line.side >= 0 ? -1 : 1;
      this.slip_side = side;
      if (line.eta < 0.12) a.dodge = true;             // too late to walk: go over
      else { a.strafe = true; a.sx = side; }
      this.slip_cd = 0.40 + Math.random() * 0.20;
    } else if (self.hands_idle && !self.roll && self.stun <= 0 && !line
        && Math.abs(self.lane) > 0.04) {
      // COME BACK ROUND. A side-step is a way OFF a line, not a new address. `resolve`
      // and `cam_resolve` both refuse a body more than LANE_REACH across the lane, so a
      // body that slips and stays there is outside every cut in the ring — including
      // its own — and two of them are a 70 s round with no strikes in it at all. Susanoo
      // against Jupiter stood at lane 0.91 for the whole clock for exactly this reason.
      // Once the line is behind him, the lane walks back to the middle.
      a.sx = -Math.sign(self.lane);
    }

    // ---- movement -------------------------------------------------------
    switch (this.mode) {
      case 'close': a.x = this.walk(self, toward); break;
      case 'reclaim':
      case 'harvest': {
        // the bank is a place, not a button: she stands on the far side of her own
        // bramble, so the cut she throws at him has to pass through it
        const wx = self.wall_x;
        if (wx == null) { a.x = this.walk(self, toward); break; }
        const dir = Math.sign(foe.x - wx) || self.facing;
        // a harvest is thrown with the longest reach in the loadout; a torch is short, so
        // the return has to be walked in to where the flame actually meets the bramble
        const near = this.mode === 'reclaim'
          ? Math.max(0.3, Math.min(BRAMBLE.stand, self.weapon.reach * 0.85))
          : BRAMBLE.stand;
        const stand = wx - dir * near;
        const gap = stand - self.x;
        a.x = this.walk(self, Math.abs(gap) > 0.12 ? Math.sign(gap) : 0);
        break;
      }
      case 'kite': {
        // A KITE IS HER PLAY. The wall is between them, so he has to come through it
        // while its vines work on him; she holds the far side of her own hedge, within
        // her own steel's reach of him, and cuts across it. Only the footwork is this
        // mode; the cuts come from the strike modes once she is in reach.
        const wx = self.wall_x;
        if (wx == null) { a.x = this.walk(self, toward); break; }
        const side = Math.sign(foe.x - wx) || self.facing;
        const stand = wx - side * BRAMBLE.stand;
        const gap = stand - self.x;
        a.x = this.walk(self, Math.abs(gap) > 0.12 ? Math.sign(gap) : 0);
        break;
      }
      case 'wall': {
        // a wall is a place, not a body: walk to where the steel crosses it and cut
        const wx = foe.wall_x;
        if (wx == null) { a.x = this.walk(self, toward); break; }
        const stand = Math.max(0.35, w.reach * 0.78);
        const gap = wx - self.x;
        a.x = this.walk(self, Math.abs(gap) > stand ? Math.sign(gap) : 0);
        break;
      }
      case 'draw': {
        // THE SHEATHED WALK-IN. Susanoo's draw is the attack, so the approach is made
        // with the hand empty and the cloud still sake-mist: he walks IN behind the
        // mist to where the blade he is about to clear can reach. The direction
        // control is both the feet and the iai angle, so a body that backs off to
        // draw banks a cut aimed behind itself — the stick is held at the body
        // instead, a rising cut through the chest, and only the feet stop when the
        // steel is already inside its own reach.
        if (this.iai_hold(self, foe)) {
          // A CLOSE DRAW, NOT A SNIPE. Nukitsuke is a cut from the sheath at the
          // body's own distance: drawing at 1.5 m put the cut's 1.75 m arc outside
          // the other titan's guard, so the opening draw was free. He closes to
          // inside the steel's reach before the hand goes to the sheath — which is
          // what walking UP to the target means.
          const reach = this.iai_reach(self);
          a.x = this.walk(self, dist > reach ? toward : 0);
          // NUKITSUKE, NOT A RISING CUT. The angle has to be non-zero for the hand to
          // bank it at all, and a rising draw (y > 0.35) is the strongest bind in the
          // game — aiming the draw there made every draw an exchange he could not
          // lose (12–0 on the cell). A draw-cut is horizontal: 0.30 banks the angle
          // and still reads as `mid`.
          a.y = 0.30;
          break;
        }
        // NO RETREAT TO CHANGE HANDS. Backing off to draw is the RIRD loop — react,
        // ignore, reject, disengage — and with the ring's walls behind both bodies it
        // ended where flight always ends: two bodies pinned at x = ±3.2 churning
        // draw/retool until the bell, 0 hits in 45 s of a mirror. The hand works
        // while the feet walk IN; inside the steel's own reach he stands, because a
        // body walking backwards in the clinch is a body being hit.
        a.x = this.walk(self, dist > 1.6 ? toward : 0);
        break;
      }
      case 'space':
      case 'retool':
      case 'reload':
        // the same rule: the weapon is changed on the way in, never on the way out
        a.x = this.walk(self, dist > 1.6 ? toward : 0); break;
      case 'grapple': {
        // the approach is the walk in; the reach is the commitment. A body that
        // keeps driving while its hand travels walks THROUGH the other body and
        // the hold starts on top of it — the reach is pressed from a set stance.
        // A REACH IN FLIGHT IS NOT A HOLD. The press commits the hand, and the
        // hand travels for frames before it closes: a brain that read the
        // travelling hand as a hold stopped naming the point it had chosen —
        // the grip then landed on whatever the nearest point was, and every
        // named take (the wing above all) died in transit. The hold begins
        // when the grip closes, not when the hand leaves.
        const holding = !!((self.grapple && self.grapple.phase === 'grip') || self.grappled_by);
        // THE FLOOR. A pinned body does not lie there: it bridges — the
        // lumbar chain lifts the hips under the hand, the spine's own answer
        // — and pushes under the hold. The escape is physics: when the
        // bridged score beats the hand, the anchor fails and the body rolls
        // out from under it. No referee, no timer.
        if (self.down > self.clock && self.grappled_by) {
          a.bridge = 1;
          a.x = toward;
          break;
        }
        a.bridge = 0;
        if (!holding) {
          a.x = self.grapple ? 0 : toward;
          // THE POINT IS A CHOICE, not the nearest of five. A heavier body, or
          // a hold already loading, reaches DOWN — the belt line and the hip,
          // where the throw lives. A lighter body, or one holding for time,
          // reaches UP — the collar, the traps and the jaw, where the steering
          // is and the throw lever is not. The full table sits behind the
          // direction; this is which part of the body the hand is sent to.
          // THE CHOICE READS THE OPPONENT. Mass decides as it always did,
          // and so does the state of the body in front of you: a foe whose
          // lumbar is ruined is a throw waiting to be taken low, whatever
          // the scale says.
          const heavy = self.body.mass >= foe.body.mass || foe.spine_well('lumbar') < 0.6;
          const loaded = self.grapple && (self.grapple.gain || 0) > 0.35;
          a.y = heavy || loaded ? -0.45 : 0.45;
          // THE HAND IS SENT — FROM WHERE THE POINT IS TAKEABLE. The belt and
          // the thigh are a hand's reach below the hang: a body pressing the
          // low game closes to three quarters of the arm before it commits,
          // because a thigh taken at the arm's far edge is a miss. The high
          // game (collar, jaw, head) is takeable at the arm's own edge and
          // presses there.
          // THE WING IS TAKEN, NOT WEATHERED. A winged foe whose buffet is
          // live names the wing: the hold pins the limb and the metre and a
          // half stops. The side is the brain's own habit, set once.
          if (foe.wings && this.wing_side === undefined) this.wing_side = Math.random() < 0.5 ? 'wing_r' : 'wing_l';
          const wing_live = foe.wings && (foe.wing_cd > 0 || (foe.wing_line && foe.wing_line.phase !== 'idle') || foe.flap_cd > 0);
          // the wing is named in the SAFE window: a wing already swinging is a
          // line in the air — take the limb between its beats, and the hold
          // survives to pin it. Taking it under a live swing is to catch the
          // beat with your own hands full.
          const wing_swing = foe.wing_line && (foe.wing_line.phase === 'windup' || foe.wing_line.phase === 'extend');
          // THE BARE FRAME. The armed grapple's holds were calibrated on its own
          // mapping; the wing-hunt joins the fight where the wings actually
          // rule it, and rides back to the armed frame with the weapons.
          if (wing_live && self.bare && !wing_swing) {
            // the wing root sits at chest height on the back: the reach aims UP
            // to it and presses at the arm's own edge — the wing is takeable
            // before the body is inside the metre and a half the beat owns
            a.y = 0.30;
            a.grab_point = this.wing_side;
          } else a.grab_point = null;
          const grab_at = a.y < 0 ? GRAPPLE.reach * 0.7 : GRAPPLE.reach * 1.15;
          if (!self.grapple && !self.grappled_by && dist <= grab_at
              && self.clock >= (self.grip_cd || 0)) a.grab = true;
        } else {
          // THE HOLD IS SHOVE, SETTLE, REPOSITION. A body that leans in at full
          // walk for the whole hold reads as a grind on the screen and scores
          // like a shove machine. A shove spends the legs (~0.35 s), the settle
          // takes the stance back (~0.45 s), and the next shove is a fresh
          // decision — the pressure arrives in bursts, out of phase between the
          // two bodies, the way a clinch is actually fought.
          if (this.shove_off === undefined) this.shove_off = Math.random() * 0.8;
          // THE TEMPERATURE IS CHEMISTRY. The 48's own drive cluster (d_drv:
          // dopamine, acetylcholine, orexin and the catecholamines against
          // prolactin and adenosine) is how driven the body is; a driven
          // body shoves on a shorter beat, a heavy one grinds slower. The
          // source's own cluster, read as authored.
          const d_drv = (self.tissue.chem.metrics && self.tissue.chem.metrics.d_drv) || 0.5;
          const tempo = 0.8 / (0.7 + 0.6 * d_drv);
          const phase = (this.t + this.shove_off) % tempo;
          a.x = phase < 0.35 ? toward : 0;
          // WHAT THE HAND TOOK DECIDES WHAT THE HOLD IS FOR. The table behind
          // the reach is the choice; the lever of the point taken is the plan:
          // a waist, a hip or a thigh (lever 0.9 and up) is a throw loading —
          // drive it, no settle, the pressure fills. A wrist, a forearm or a
          // collar steers and rides — and a ride that builds nothing goes:
          // drop it and reach again for the point the situation wants, with
          // a beat between so the hand does not churn.
          // THE RE-REACH AIMS TOO. Most holds are taken in the churn of the
          // clinch — a hold broken, a ride dropped, a counter-grip — and a
          // re-reach with no vertical fell to the nearest point (the wrist)
          // whatever the body wanted. The same choice governs: the heavy or
          // loading body reaches down for the throw levers, the light one up
          // for the control grips.
          const heavy2 = self.body.mass >= foe.body.mass;
          a.y = heavy2 || (self.grapple && (self.grapple.gain || 0) > 0.35) ? -0.45 : 0.45;
          const g = self.grapple;
          if (g && g.phase === 'grip' && g.anchor) {
            const lever = ANCHORS[g.anchor] ? ANCHORS[g.anchor].lever : 1;
            // THE WING IS THE POINT THE HAND LOOKS FOR. A hold on a throw lever
            // is a fine answer to a wrestler and no answer at all to a wing
            // beating over it — the beat lands whether the thigh is held or
            // not. A body holding a point that is not the wing, while the wing
            // lives, lets the ride go and reaches for the limb itself: the
            // hand-fight a clinch actually is. And a wing once taken is not a
            // ride to be dropped while the threat it answers still stands —
            // the pin is the point of taking it.
            const wing_live = foe.wings && (foe.wing_cd > 0 || (foe.wing_line && foe.wing_line.phase !== 'idle') || foe.flap_cd > 0);
            const held_wing = !!ANCHORS[g.anchor].wing;
            const stale_ride = lever < 0.9 && (g.gain || 0) < 0.15 && g.t > 1.1 && !(held_wing && wing_live);
            // the throw lever is worth nothing under a beating wing: the drive
            // gives way to the hand-fight too, at any lever, once the hold has
            // had its chance to load
            const wing_swing = foe.wing_line && (foe.wing_line.phase === 'windup' || foe.wing_line.phase === 'extend');
            const wing_hunt = wing_live && self.bare && !wing_swing && !held_wing && (g.gain || 0) < 0.5 && g.t > 0.8;
            const let_go = wing_hunt || stale_ride;
            if (let_go) {
              if (this.regrab_cd === undefined || this.t >= this.regrab_cd) {
                a.grab = true;
                this.regrab_cd = this.t + 0.6;
              } else if (lever >= 0.9) a.x = toward;
            } else if (lever >= 0.9) a.x = toward;
          }
        }
        break;
      }
      case 'strike':
      case 'strike_far': {
        // Footwork, not a charge: every cut in this game needs a balanced body,
        // and walking is what unbalances it. He steps while he is out of line, and
        // STANDS while he cuts. The old rule walked through the swing, so a
        // pressing fighter was unbalanced two thirds of the time and swung seven
        // times in seventy seconds.
        const inRange = dist <= w.reach * (this.press ? 0.95 : 1.15);
        // THE WALL IS NOT A PLACE TO WALK INTO. Her own hedge is a body's width ahead,
        // so a step taken toward him is a step the push-out cancels — and a step that
        // never lands never plants the foot. Standing does not finish a step either: a
        // step AWAY from the hedge was tried and was worse (61% of rounds against 69%),
        // so with the hedge in the way the body stands and lets the foot plant, and
        // the balance it buys is still the thing this does not fix.
        const hedged = this.her_hedge(self, foe)
          && Math.abs(self.wall_x - self.x) < 0.45;
        a.x = this.walk(self, inRange && (self.balanced() || hedged) ? 0 : toward);
        break;
      }
      case 'shoot':
        a.x = this.walk(self, self.charge > 0.1 ? 0 : -toward); break;
      case 'nova':
      case 'recover':
        a.x = this.walk(self, 0); break;
      case 'hurl': {
        // A throw is a closing move, not a siege. This used to fall through to
        // `default` and never move at all, so a hammer at the far wall threw at a
        // bowman until the body was empty and then had nothing left to walk in
        // with. He throws on the way in, and the throw becomes a cut as soon as
        // there is something within the arm's reach to cut.
        a.x = this.walk(self, dist > w.reach * 1.15 ? toward : 0);
        break;
      }
      default: break;
    }

    // ---- the reflex -----------------------------------------------------
    // An incoming cut is answered with a cut, not a block. This is the whole
    // combat thesis: you cam their line with your own. It runs every frame, not
    // on the decision clock, because a cut lives about a tenth of a second.
    this.reflex_cd = Math.max(0, (this.reflex_cd || 0) - dt);
    // THE ANSWER PLANTS THE FEET. The old guard demanded a balanced stand
    // before the reflex would even look — and a body walking into a kiting
    // wing is never balanced, so it walked the whole approach with its hands
    // down while the buffet worked it over (jupiter: zero extend frames in
    // eight bare matches against the wing). A threat inside the air its own
    // line can meet stops the walk; the swing fires off the plant, the way
    // answering a line costs the step you were taking.
    const reflex_threat_live = this.reflex && this.reflex_cd <= 0 && self.hands_idle
      && !self.drawing && self.sheathe_t <= 0 && self.weapon.type === 'blade'
      && foe.limbs.some((h) => h.phase === 'windup' || h.phase === 'extend')
      && dist < Math.max(self.weapon.reach,
        foe.limbs.find((h) => h.phase === 'windup' || h.phase === 'extend')
          ? ((WEAPONS[foe.limbs.find((h) => h.phase === 'windup' || h.phase === 'extend').weapon] || UNARMED).reach || 0.55)
          : 0) * 1.10;
    // the plant is the bare answer: the walking body is never balanced
    // against a kiting wing. The armed dance was calibrated standing.
    if (reflex_threat_live && self.bare && !self.balanced()) a.x = 0;
    if (this.reflex && this.reflex_cd <= 0 && self.hands_idle && !self.drawing && self.sheathe_t <= 0
        && self.weapon.type === 'blade' && self.balanced()) {
      // THE WING IS A LIMB. The reflex scanned the hands alone, so the buffet —
      // the wing's own metre and a half — was an incoming line no brain ever
      // answered: 294 buffet hits across eight bare matches, zero cams. A limb
      // on the way in is answered like a hand.
      const threat = foe.limbs.find((h) => h.phase === 'windup' || h.phase === 'extend');
      // only answer a line whose air our own line can meet: the bind happens
      // where the two drawn steels cross, so the bound is the THREAT's reach —
      // a wing arc owns air a metre and a half out, and a body inside that air
      // can meet it with its own line however short its reach. The old bound
      // (the answerer's own reach) left the buffet unanswerable: no hand ever
      // saw the line that was hitting it.
      const threat_reach = threat ? ((WEAPONS[threat.weapon] || UNARMED).reach || 0.55) : 0;
      const bound = Math.max(self.weapon.reach, self.bare ? threat_reach : 0) * 1.10;
      // a reflex is still a decision: one roll per incoming cut, so the better
      // the fighter the more often it sees the line — and it still misses some
      if (threat && dist < bound) {
        if (this.reflex_on !== threat) {
          this.reflex_on = threat;
          this.reflex_roll = Math.random() < [0.55, 0.9, 1][this.level];
        }
        // THE ANSWER TIMES THE LINE. The counter's own windup delays it, so a
        // fast answer fired at the start of a slow windup is in RECOVER by the
        // time the threat extends — the two lines never share the air (the
        // buffet's 0.34 s coil against a 0.07 s jab passed 0.22 clear). Fire
        // so the lines cross: the counter leaves home as the threat is about
        // to.
        const t_tw = (WEAPONS[threat.weapon] || UNARMED).windup || 0.1;
        const my_tw = self.weapon.windup || 0.06;
        const timed = threat.phase === 'extend' || threat.t >= t_tw - my_tw - 0.03;
        // the cross-timing is calibrated in the bare frame too: the armed
        // answers keep their own verified rhythm until the weapons return
        if (this.reflex_roll && (timed || !self.bare)) {
          a.le = true;
          a.answer = true;   // the counter, not a fist: the one strike the bare gate admits
          // THE REFLEX ANSWERS WITH A LINE, NOT A COIN. Rolling which hand answers
          // meant half the answers came from the back hand — which is holding the
          // torch she drew into it — so a reflex was a torch cut that never bound
          // anything. The roll decides whether he sees it; the steel decides which
          // hand swings.
          const sh = this.strike_hand(self);
          this.key(sh === 1 ? 'rh' : 'lh', 0.05);
          this.reflex_cd = 0.3 + Math.random() * 0.2;
        }
      } else {
        this.reflex_on = null;
      }
    }

    // THE GEAR THE HANDS CANNOT REPLACE. Two pieces sat at 0.0 uses a match
    // because the brain's command object had no press for them at all —
    // player-only gear in an AI-measured game.
    // THE MIRROR IS THE ANSWER THE HANDS CANNOT GIVE. The reflex answers an
    // incoming cut with a cut of your own; the Yata answers the cut the
    // hands are busy, drawing, or off balance for — a blade already
    // extending inside reach, not a windup it could still be answered in.
    // One use a match, so it is spent on the threat the body could not
    // otherwise meet, and never while the mirror is already held.
    if (self.trinkets.yata && !self.trinkets.yata.spent && self.reflect <= 0) {
      const landed = foe.limbs.find((h) => h.phase === 'extend');
      const can_reflex = this.reflex && this.reflex_cd <= 0 && self.hands_idle && !self.drawing
        && self.sheathe_t <= 0 && self.weapon.type === 'blade' && self.balanced();
      if (landed && dist < self.weapon.reach * 1.4 && !can_reflex) this.key('mirror', 0.05);
    }
    // THE NECKLACE CATCHES A BODY CROSSING INTO THE STORM. One use a match:
    // the field roots everyone standing in it, so it is thrown at the gap
    // the foe is already closing — close enough that the root buys the
    // exchange, far enough that he is walking into it, not standing in it.
    if (self.trinkets.magatama && !self.trinkets.magatama.spent
        && dist > 1.0 && dist < 2.4 && !self.ko && self.balanced()) {
      this.key('beads', 0.05);
    }

    // AN ARROW IS ANSWERED WITH A LINE, NOT A SHIELD. Every weapon in the game can
    // already cam a shot — the shot loop in cam_resolve() is the same bind as blade on
    // blade, and an arrow that meets a line is spent on it — but nothing ever tried.
    // A shot that will arrive inside the steel's own air is met with a cut through its
    // path; the bind is what the cut is for, and the reversal is the prize for taking it.
    const arrow = self.incoming;
    if (this.reflex && this.reflex_cd <= 0 && arrow && arrow.t < 0.20
        && self.hands_idle && !self.drawing && self.sheathe_t <= 0
        && self.weapon && self.weapon.type !== 'bow' && self.balanced()) {
      const hand = this.strike_hand(self);
      if (hand !== null) {
        this.key(hand === 0 ? 'lh' : 'rh', 0.05);
        this.reflex_cd = 0.16;
      }
    }

    // ---- actions --------------------------------------------------------
    const idle = self.hands_idle && !self.drawing && self.sheathe_t <= 0;

    // THE GRAPPLE IS THE OTHER REACH. A body that already has a hand on it reaches
    // back with the same press the grabber used — the hold is a contest, not a lock.
    if ((self.grappled_by || self.mode === 'grapple') && !self.grapple && self.grapple_hand(0)) {
      this.key('grab', 0.05);
    }

    // only when the hand is actually empty: a stale mode must not cycle the weapons
    // The draw is the attack. A hand press draws *and* queues the cut that lands
    // as the steel clears, so the bot gets the iai bonus and its draw puts a line
    // in the air at the same moment yours does. Tab-drawing into a later swing
    // gave it neither.
    if (this.mode === 'draw' && idle) {
      // THE FRONT HAND DRAWS FIRST. An empty back hand is not the hand that draws
      // first: arming it before the main hand is how a body with a board ends up
      // fighting one-handed behind it. The front hand takes its steel; if that
      // steel is a haft the back hand then takes the shaft, and only a weapon that
      // leaves the hand free is a reason to arm the back hand at all.
      const main = self.slot ? WEAPONS[self.slot.id] : null;
      const arm_free = self.shield_slot >= 0 && self.hold[1].state === 'free'
        && !(main && main.two_hand);
      // THE SHEATH WAITS FOR THE RANGE. An iai body does not clear steel at three
      // metres: the hand goes to the sword when the draw-cut can reach the body in
      // front of it, and until then he walks in with the cloud still mist. Pressing
      // the draw on spawn made the walk-in a fiction — the sword was out before the
      // bodies had closed and the whole approach was made in storm.
      const iai_wait = this.iai_hold(self, foe) && dist > this.iai_reach(self);
      // THE BACK HAND ARMS STEEL, AND THE BOARD WHEN THERE IS NO STEEL LEFT. A hand
      // press draws *and* queues the cut that lands as the steel clears, so an
      // off-draw of the aegis was a shield swung as a draw-cut — one cut in five of
      // Jupiter's, and the board rule counted every one of them. So the back hand
      // reaches for an edge while any edge is unspent, and reaches for the board only
      // when the body has nothing else on it. Refusing the board outright left
      // `off_first: 'aegis'` dead config and the biggest guard in the game (0.45) out
      // of the fight: twelve bot fights, 0 of 372 blows met by it, because only an
      // empty body ever put the board in a hand.
      const off_reach = self.draw_candidates(1).filter((k) => !self.holstered(k));
      const off_steel = off_reach.filter((k) => !(WEAPONS[self.slots[k].id] || {}).shield);
      const off_try = off_steel.length ? off_steel : off_reach;
      // the point, not the number: the hand goes to the place the policy chose
      const off_free = self.hold[1].state === 'free';
      if (off_try.length && off_free) self.off_want = self.anchor_of(off_try[0]);
      // THE FRONT HAND REACHES FOR AN EDGE WHILE ANY EDGE IS UNSPENT. The point
      // table is the body's and unfiltered (anchor.test: pointing left finds the
      // board at the shoulder), and with the steel spent the shoulder is the
      // most forward point on the rack: the front hand drew the board while the
      // gladius sat in the belt, and the board guarded nothing in the back hand.
      // The rule the back hand already lives by - steel first, the board only
      // when nothing else is left - is the front hand's too: when the direction
      // would put the board in the front hand and steel is still on the belt,
      // the hand is told the steel instead. Only that case takes the named
      // reach: a steel draw keeps its draw-cut.
      if (self.hand_slot < 0) {
        const pick = self.default_slot(0);
        if (pick >= 0 && (WEAPONS[self.slots[pick].id] || {}).shield) {
          const c0 = self.draw_candidates(0).filter((k) => !self.holstered(k) && !(WEAPONS[self.slots[k].id] || {}).shield);
          if (c0.length) {
            const best = c0.sort((x, y) => WEAPONS[self.slots[y].id].power - WEAPONS[self.slots[x].id].power)[0];
            if (self.want_slot < 0) self.want_slot = best;
          }
        }
      }
      if (self.hand_slot < 0 && !iai_wait) this.key('lh', 0.05);
      // a back hand that already holds something is not told to draw again: the
      // press would put its own weapon away and the fight becomes a draw loop
      else if (self.hand_slot >= 0 && arm_free && off_try.length && off_free) this.key('off_draw', 0.05);
    }
    // THE BACK HAND ARMS ON ITS OWN CLOCK. The off-draw above lives inside the
    // draw mode's window, and the front hand's draw-cued cut (or a downed body's
    // get-up hands) holds both hands busy past the brain's next decision tick:
    // the mode leaves 'draw' before the back hand ever sees an idle frame, and
    // the board never reaches the hand that guards with it (measured, level 3:
    // the front hand drew the gladius at 37.3 s, the back hand stayed empty to
    // the bell). The back hand's reach is its own: whenever the front hand
    // holds something that leaves the back hand free and the back hand is
    // empty, it reaches for its point - steel first, the board when nothing is
    // left - on the idle frame the body's own start_draw asks for.
    {
      const main = self.slot ? WEAPONS[self.slot.id] : null;
      const arm_free = self.shield_slot >= 0 && self.hold[1].state === 'free'
        && !(main && main.two_hand);
      if (arm_free && idle && self.hand_slot >= 0) {
        const off_reach = self.draw_candidates(1).filter((k) => !self.holstered(k));
        const off_steel = off_reach.filter((k) => !(WEAPONS[self.slots[k].id] || {}).shield);
        const off_try = off_steel.length ? off_steel : off_reach;
        if (off_try.length) {
          self.off_want = self.anchor_of(off_try[0]);
          this.key('off_draw', 0.05);
        }
      }
    }

    // The want is STATE, not a press. A 50 ms pulse is swallowed by a stun and
    // missed by a cut cycle longer than the decision clock, which is how a dry
    // fight was fought with whatever was in the hand. The body reaches for this
    // when it can, and clears it when it has.
    if (this.mode === 'retool' && self.hand_slot !== this.want) {
      self.want_slot = this.want;
    }

    if (this.mode === 'reload' && idle) {
      // a dry blade is still steel: sheathing it to draw nothing is not a reload,
      // and a body that puts its edge away mid-clinch has disarmed itself
      if (this.ready_next(self)) {
        const fresh = self.draw_candidates(0)
          .filter((k) => !self.holstered(k) && k !== self.hand_slot
            && self.slots[k].joules >= WEAPONS[self.slots[k].id].cut)[0];
        if (fresh != null) self.want_slot = fresh;
      }
    }

    if (this.mode === 'shoot' && !idle) {
      // nothing to do, the bow needs the hand
    } else if (this.mode === 'shoot' && self.weapon.type === 'bow') {
      // HOLD THE DRAW UNTIL THE FEET ARE UNDER HIM. This used to let go the instant
      // the charge passed 0.62 — mid-step — which is a half arrow, and a half
      // arrow was the whole of Apollo's losing margin. The shot is loosed on the
      // plant; off the ground, the hover IS the plant.
      const braced = self.feet.every((f) => f.planted) || self.lift > 0.2;
      // BOW TIMING AGAINST A CHARGE. Waiting for a full draw and a plant is right at
      // range and wrong against a body that is already crossing the gap: a 0.95 s
      // charge is longer than 3 m of his approach, so the archer who insists on the
      // full draw never looses at all. Inside 2.6 m a half-drawn arrow goes — it is
      // half an arrow, and half an arrow at the right moment is the whole weapon.
      const rush = dist < 2.6;
      const ready = self.charge >= (rush ? 0.35 : 0.62) && (braced || rush);
      a.lh_down = !ready;
      // the hover is his brace, so take it while the string is coming back
      // the air is bought by the stroke: beat while the string is coming back,
      // and take the top of the stroke as the brace
      if (self.wings && self.flap_cd <= 0 && self.lift < 0.2 && self.wing_cd <= 0) {
        this.key('lk', 0.06);
        this.key('rk', 0.06);
      }
      // and if the air is not there yet, the laurel buys the steadiness the feet
      // cannot: a shot fired off a moving stance is half an arrow
      if (self.trinkets.laurel && !self.trinkets.laurel.spent && self.steadied <= 0
          && self.charge > 0.35 && !self.feet.every((f) => f.planted) && self.lift < 0.2) {
        this.key('laurel', 0.05);
      }
    }

    // a weapon lying on the ground is worth one bird
    if (idle && self.trinkets.eagle && !self.trinkets.eagle.spent && self.loose_count > 0) this.key('eagle', 0.05);

    // THE POMEGRANATE. A wall is planted in the middle distance, where it is a
    // barrier with its own vines. One seed, spent in the planting: she does not
    // replant what is already up.
    this.wall_cd = Math.max(0, this.wall_cd - dt);
    const seed = self.trinkets.pomegranate;
    if (idle && seed && !seed.spent && !self.wall_lost && self.wall_x == null
        // THE WALL GOES UP IN THE CLINCH'S FACE. She walls the clinch: the
        // old policy planted only at the middle distance, so a body that
        // closed fast never met her wall at all. One seed, the same cost,
        // planted where the fight actually is.
        && this.wall_cd <= 0 && dist > 0.9) {
      this.key('lk', 0.06); this.key('lf', 0.06);
      this.wall_cd = 2.5;
    }

    // THE CROWN is a break, and it is worth taking once the body has already been
    // taken: pinned where something can reach it
    if (self.trinkets.crown && !self.trinkets.crown.spent && !self.ko
        && (self.stun > 0.10 || self.snare > 0.10) && dist < 2.2) {
      this.key('crown', 0.05);
    }

    if (this.mode === 'hurl' && idle) {
      // the flint is struck before the throw: a line in the air is the one line he
      // can put a point on, and the hand it finds lets go of its steel
      const flint = self.trinkets.silex;
      if (flint && !flint.spent && !self.silex_armed && this.level >= 1) this.key('silex', 0.05);
      // THE THROW LEAVES THE HAND THAT HOLDS THE BLADE. `rh` was hardcoded, so a body
      // whose right hand was on the board threw whatever that hand had — one aegis cut
      // in ten of Jupiter's was a shield put into the air.
      const th = self.weapon.shield
        ? (self.off_slot >= 0 && !(WEAPONS[self.slots[self.off_slot].id] || {}).shield ? 1 : null)
        : 0;
      if (th !== null) this.key(th === 1 ? 'rh' : 'lh', 0.05);
    }

    // the oracle is spent where a bind is coming: inside the other weapon's reach
    if (idle && self.trinkets.delphi && !self.trinkets.delphi.spent && self.foresaw <= 0
        && self.weapon.type === 'blade' && this.level >= 1
        && dist <= (foe.weapon ? foe.weapon.reach : 1.0) + 0.30) {
      this.key('delphi', 0.05);
    }

    // the wings answer what walks inside the bow: a buffet needs no hand, so it
    // is the one weapon he can use while the other two are committed
    // the dual-wield case, and only that: a wing answers a body that walks in
    // while the hands are already committed to something else
    // THE THIRD LIMB ANSWERS THE CLINCH. This test could never fire: `idle` already
    // means `hands_idle`, so `idle && !hands_idle` was a contradiction and Apollo's
    // one no-hand line never existed (0.1 hits a match). A wing is a limb, not a
    // hand — it beats whenever the wing is free and a body is inside the buffet,
    // whatever the hands are doing. Against a body that walks him down that is the
    // answer his kit was built to have: 1.35 m of line that costs no hand at all.
    if (self.wing_line && self.wing_line.phase === 'idle' && self.wing_cd <= 0
        && self.stun <= 0 && self.lift < 0.2 && !self.drawing
        && dist <= WING.buffet.reach * 0.95) {
      this.key('wing', 0.05);
    }

    // THE BEAT OUT OF THE CLINCH. A body walking him down is not a body he has to
    // meet on the ground: one downstroke carries him over the low line and out of a
    // chest-height cut, and the Pythian light holds him at the top long enough to
    // bend the bow. The wings were only ever used to brace a shot he had already
    // decided to take; this is the other half of the aura — the archer refusing the
    // clinch instead of standing in it with a greatsword.
    if (self.cls.aura_id === 'pythian' && self.wings && self.lift < 0.2
        && self.flap_cd <= 0 && self.stun <= 0 && !self.drawing
        && dist < 2.0 && self.sheathe_t <= 0) {
      this.key('lk', 0.06);
      this.key('rk', 0.06);
    }

    // A HARVEST LINE. The cut that crosses her bramble is the one that pays her:
    // the wall stops it, so it is a cut spent on her own body instead of his.
    if (this.mode === 'harvest' && idle && self.balanced()
        && self.weapon.wall_bank && self.wall_x != null
        && Math.abs(self.x - self.wall_x) <= self.weapon.reach * 0.95) {
      // never the last of it: a cut that empties the wall kills the seed with it
      const take = Math.min(self.wall_hp, self.weapon.harvest * BRAMBLE.drain);
      if (self.wall_hp - take >= BRAMBLE.keep) {
        const hand = this.strike_hand(self);
        if (hand !== null) this.key(hand === 0 ? 'lh' : 'rh', 0.05);
      }
    }

    // THE RETURN. The torch is the only way a seed comes home, so the last cut she
    // throws at her own bramble is a burning one — and the whole gamble is that she
    // gets the flame to it before his steel takes the last of it.
    if (this.mode === 'reclaim' && idle && self.balanced()
        && self.weapon.burn && self.wall_x != null
        && Math.abs(self.x - self.wall_x) <= self.weapon.reach * 0.95) {
      const hand = this.strike_hand(self);
      if (hand !== null) this.key(hand === 0 ? 'lh' : 'rh', 0.05);
    }

    if ((this.mode === 'strike' || this.mode === 'strike_far' || this.mode === 'wall') && idle && self.balanced()) {
      const w2 = self.weapon;
      const cut = CUTS[this.aim] || CUTS.mid;
      const reach = w2.reach * cut.reach;
      // a wall is cut from where the steel crosses it, not from where the body is
      const gap = this.mode === 'wall' && foe.wall_x != null ? Math.abs(foe.wall_x - self.x) : dist;
      if (gap <= reach + 0.28) {
        if (this.aim === 'thrust') a.le = true;
        if (this.aim === 'overhead') a.rk = true;
        if (this.aim === 'low') a.y = -1;
        if (this.aim === 'rising') a.y = 1;
        // THE ATTACKING PRESS BELONGS TO STEEL. A board is a line you raise — it
        // answers an incoming cut in the reflex and it guards — but a plan of
        // attack that ends in a 9 power shield is not a plan. This is where two
        // thirds of the anvil's cuts were coming from: every other press picked
        // the hand that happened to be holding his own board.
        const hand = this.strike_hand(self);
        if (hand !== null) this.key(hand === 0 ? 'lh' : 'rh', 0.05);
      }
    }

    if (this.mode === 'nova') {
      a.le = true;
      a.re = true;
      if (!this.nova_sent && self.elbows[0] > 0.6 && self.elbows[1] > 0.6) {
        // and the blast comes out of the hand that is holding it, not out of the board
        const main = WEAPONS[(self.slots[self.hand_slot] || {}).id] || {};
        const nh = main.nova ? 0
          : (self.off_slot >= 0 && (WEAPONS[self.slots[self.off_slot].id] || {}).nova ? 1 : 0);
        this.key(nh === 1 ? 'rh' : 'lh', 0.05);
        this.nova_sent = true;
      }
    }

    // the weight command rides beside the stick, never in it
    if (this.wcmd) { a.w = this.wcmd; this.wcmd = 0; }

    // ---- pulses + held feet --------------------------------------------
    for (const k in this.pulse) {
      if (this.t < this.pulse[k]) a[k] = true;
      else delete this.pulse[k];
    }
    if (this.hold_foot === 0) a.lf = true;
    if (this.hold_foot === 1) a.rf = true;

    return a;
  }

  // The storm blade the iai draw is built around, and how close the body has to be
  // before the hand may go to it. One reading, used by the feet and the press.
  iai_blade(self) {
    return self.cls.loadout
      .map((id) => WEAPONS[id])
      .filter((x) => x && x.storm && x.type === 'blade')
      .sort((x, y) => y.reach - x.reach)[0];
  }
  iai_reach(self) {
    const b = this.iai_blade(self);
    return (b ? b.reach : 1.2) * 0.72;
  }
  // IS A SHEATHED WALK AVAILABLE AT ALL? Walking in with the hand empty is a
  // decision, not a doctrine: the mist eats arrows and staggers a body inside it, but
  // it does not shorten a 2.6 m whip. Against steel that outranges the sword, he
  // draws at once and arrives armed; the empty-hand approach is for a foe whose own
  // reach the sheath can cross.
  iai_hold(self, foe) {
    if (self.cls.ability.id !== 'iai' || self.hand_slot >= 0) return false;
    const b = this.iai_blade(self);
    const reach = b ? b.reach : 1.2;
    const foe_reach = foe.weapon ? foe.weapon.reach : 0;
    return foe_reach <= reach * 1.15;
  }

  ready_next(self) {
    return self.slots.some((s, i) => i !== self.hand_slot && !s.spent && s.joules >= WEAPONS[s.id].cut
      && !self.holstered(i));
  }

  // What should be in this hand, given the range this fight is actually at.
  retool(self, dist) {
    // The WANT is a decision and can be made mid-swing; only the reach is gated on
    // the hands being idle (start_draw refuses while a cut is travelling). Waiting
    // for idle here meant a fighter swinging every 0.28 s never found the gap in a
    // 0.24 s decision clock, and fought a dry body with whatever was in her hand.
    if (self.drawing || self.hand_slot < 0) return null;
    // A DRY BLADE IS STILL STEEL — for her. Requiring `joules >= cut` here meant
    // a sheath that was merely out of charge counted as no weapon at all, so a
    // body with nothing left but the torch in it "had nothing to draw" and fought
    // with the torch. `begin_cut` does not agree: dry steel cuts at 45% power and
    // 1.35× the time, which is still a cut. It is scoped to her because the rule
    // moved Susanoo v Jupiter (one match, +15 hp for Susanoo): the other three
    // titans keep the old filter until their own loadouts are measured.
    const usable = self.slots
      .map((s, i) => ({ s, i, w: WEAPONS[s.id] }))
      .filter((x) => !x.s.spent && !self.holstered(x.i)
        && (self.cls.id === 'persephone' || x.s.joules >= x.w.cut));
    if (!usable.length) return null;

    const cur = self.weapon;
    // A BOARD IN THE HAND IS A WEAPON. This used to swap off a shield the moment any
    // steel was back on its charge: a board was a last resort, not a plan. Between
    // that rule and the draw's own refusal, the aegis was the one weapon the body
    // could not hand over. There is no shield branch left here; the bands below are
    // about reach, and the board's reach is 0.78 like anything else's.
    // PERSEPHONE'S RANGE IS HER KIT'S, NOT ONE WEAPON'S. The whip is what she has
    // at distance — and while the bramble stands it is thrown from the bramble. The
    // hook is what she has inside it. The scepter is the middle, and the one line
    // the wall does not stop. The torch is not a sword: a hand holding it when
    // something closes has made a mistake, and the first thing it does is correct
    // it. Wide bands, because a draw costs her the beat it buys.
    if (self.cls.id === 'persephone' && self.hand_slot >= 0) {
      const pick = (id) => usable.find((x) => x.s.id === id && x.i !== self.hand_slot);
      const id = self.weapon_id;
      const wall = self.wall_x != null;
      // the torch does one thing, and fighting with it is not that thing
      if (id === 'torch') {
        const next = pick('sickle') || pick('key_scepter') || pick('whip');
        if (next) return next.i;
      }
      // THE BANDS HAVE A DEADBAND. These used to switch at one distance each, so a
      // fight that sits on 1.40 m or 2.15 m swapped weapons on every decision: 11.7
      // draws a round and a hand empty for a quarter of it, against 2.9 draws with no
      // wall at all. A band edge is now a band *width* — the swap has to clear the
      // edge by HUG before it is worth the draw, so the hand stays where it is while
      // the fight hovers.
      const HUG = 0.20;
      // the hook inside, the scepter in the middle: her two steel answers
      if (id === 'sickle' && dist > 1.40 + HUG) { const sc = pick('key_scepter'); if (sc) return sc.i; }
      if (id === 'key_scepter' && dist < 1.15 - HUG) { const s = pick('sickle'); if (s) return s.i; }
      // THE WHIP IS A FAR WEAPON, NOT A WALL WEAPON. It used to come out the moment a
      // bramble stood and the fight was past 2.15 m, which is every fight with a wall
      // up — so she spent the round lashing from behind her own bramble with the 6-power
      // arm of her kit, landing 14.8 hp a cut against 17.1 with steel, and every round
      // with a wall ran twice as long for it. She walks through her own hedge: the wall
      // is a screen she fights from, not a place to stand at arm's length. The whip only
      // answers a target she genuinely cannot close on.
      if (id === 'whip' && (dist < 2.45 - HUG || !wall)) { const sc = pick('key_scepter') || pick('sickle'); if (sc) return sc.i; }
      if (id !== 'whip' && wall && dist > 2.7 + HUG) { const wq = pick('whip'); if (wq) return wq.i; }
    }
    // THE POLEARM IS THE APPROACH, NOT THE ANSWER. Susanoo walks a fight in behind 2.15 m
    // of borrowed naginata — the mist is up while it is out, and its reach is what makes
    // an archer or a board come to him — and then the belt kept it out at every distance:
    // 25.4 s of a 33 s round, because it is the longest blade he owns. But the storm is
    // on the Kusanagi: inside the naginata's own reach the extra length buys nothing and
    // costs the faster cut and the iai draw. Measured on the Apollo cell, the bot stood
    // at 0.55-1.16 m holding the 2.15 m weapon while the golden sword out-traded it.
    if (self.cls.storm && self.hand_slot >= 0) {
      const storm = usable.find((x) => x.w.storm && x.i !== self.hand_slot);
      if (self.weapon_id === 'sakahoko' && storm && dist < 1.75) return storm.i;
    }
    if (cur.type === 'bow' && this.sticky > 0) return null;
    if (cur.type === 'bow' && dist < 1.15) {
      const blade = usable.filter((x) => x.w.type === 'blade' && x.i !== self.hand_slot)
        .sort((x, y) => y.w.reach - x.w.reach)[0];
      return blade ? blade.i : null;
    }
    // the bow is a mid-range weapon in this ring, not a sniper rifle — except in
    // the air, where the hover is the brace and nothing on the ground can reach the
    // string. Up there the bow is the only weapon worth holding.
    // AND NOT INTO A CHARGE. Drawing a bow at 1.8 m against a body already crossing
    // the gap is a free hit: 0.45 s of draw with the string hand out of the fight.
    // The bow comes out where there is room for it, or in the air where the hover is
    // the brace — and inside 2.4 m on the ground the sword stays in the hand.
    if (cur.type === 'blade' && (dist > 2.40 || self.lift > 0.2)) {
      const bow = usable.find((x) => x.w.type === 'bow');
      if (bow) return bow.i;
    }
    if (self.slot && cur.cut && self.slot.joules < cur.cut) {
      const best = usable.filter((x) => x.i !== self.hand_slot)
        .sort((x, y) => y.w.power - x.w.power)[0];
      return best ? best.i : null;
    }
    return null;
  }

  decide(self, foe, dist, toward) {
    const w = self.weapon;
    const prev = this.mode;

    // being hit is not a reason to walk backwards: hold your ground and reset
    if (self.stun > 0 || self.ko) { this.mode = 'recover'; return; }

    // THE BLOOD BANK, ASKED FOR. Eating her own bramble is a decision with a
    // price and a window, so it is a mode of its own rather than something that
    // happens when a cut wanders through the wall.
    // taking the seed back comes first: a wall with nothing left to eat is a seed one
    // enemy cut from being gone, and the torch is the only thing that saves it
    if (this.reclaim_want(self, foe, dist)) {
      const slot = this.reclaim_slot(self);
      if (slot !== null && slot !== self.hand_slot) { this.want = slot; this.mode = 'retool'; return; }
      this.mode = 'reclaim';
      return;
    }

    if (this.bank_want(self, foe, dist)) {
      const slot = this.bank_slot(self);
      if (slot !== null && slot !== self.hand_slot) { this.want = slot; this.mode = 'retool'; return; }
      this.mode = 'harvest';
      return;
    }

    // A KITE IS HER PLAY, NOT A RETREAT: see kite_want below.
    if (this.kite_want(self, foe, dist)) { this.mode = 'kite'; return; }

    // A HAND ALREADY ON A BODY KEEPS IT: the hold is the plan until it resolves.
    if (self.grapple || self.grappled_by) { this.mode = 'grapple'; return; }

    // A STRING IS NOT A PERSEPHONE RULE. A body that has already landed this beat of a
    // run keeps the run: the next blow inside the window is worth more than the one
    // before it, so the plan is the cut — not a swap, not a retreat, not a hesitation.
    // Every titan runs this, and it is the same string the wall's chain counts.
    const run = self.chain_on(foe);
    if (run > 0 && run < BRAMBLE.chain_len) {
      const w2 = self.weapon;
      const live = w2 && w2.type === 'blade' && self.hand_slot >= 0 && !self.drawing
        && (self.cls.id === 'persephone' || (self.slot && self.slot.joules >= w2.cut));
      if (live) {
        this.press = (foe.weapon ? foe.weapon.reach : 0) > w2.reach;
        this.aim = this.pick_aim(self, foe, dist, w2.reach * 1.05);
        this.mode = dist <= w2.reach * (this.press ? 1.15 : 1.02) ? 'strike' : 'strike_far';
        return;
      }
    }

    // A BODY DOES NOT REDRAW THE BELT ON A DRIFTING DISTANCE. The weapon in her hand
    // sets how close she wants to stand, and standing closer crosses the same band
    // edge that asked for the swap: retool, approach, retool. With a wall up that was
    // 8.1 draws a round against 1.6 without one, and a hand empty for a fifth of the
    // fight. A swap now holds for RETOOL_HOLD seconds unless the steel in the hand
    // cannot reach the fight at all.
    // 1.5 s was tried and it cost the bare arm a third of its swings: the swap is a
    // commitment, but a longer one traps the body in the band it wanted to leave.
    const RETOOL_HOLD = 0.9;
    const stranded = dist > (self.weapon.reach || 0) * 1.35;
    // A BELT CHANGE IS NOT A WAY TO CROSS THE RING. `stranded` means the steel in
    // hand cannot reach the fight in front of it; it is not a licence to churn the
    // belt at six metres, which was the other half of the corner livelock. At range
    // the answer is the weapon already in the hand and the feet under it.
    const far = dist > 3.0;
    // AND IT IS NOT A THING TO DO IN SOMEONE'S GUARD. Inside the reach of the weapon
    // already in hand, the sheathe is a beat with no steel in front of a body that can
    // hit you — and the empty hand invites the grapple that follows it. Susanoo spent a
    // whole 70 s round at 0.55 m drawing and sheathing against a body reaching for him:
    // no cut, no clinch that filled, nothing but a belt going round.
    // ...unless the thing in the hand is a board. A board is a line you raise, not a
    // plan of attack, and `retool` already knows to trade it for steel; holding it
    // there with the gate shut is how 20% of Jupiter's cuts became shield rams.
    const in_guard = !self.weapon.shield && dist <= (self.weapon.reach || 1.0) * 0.85;
    // THE HEDGE HOLDS THE HAND IT HAS. While her own bramble is between them and the
    // steel in her hand already reaches him across it, the belt is not the answer: a
    // swap is two sheaths of no steel for a line she can throw now. This was a third
    // of a wall round spent drawing and swapping — 18% and 11% against 10% and 3%
    // with no wall — because she works the hedge at the range where the doctrine
    // wants to change weapons.
    const hedge_own = self.hand_slot >= 0 && this.her_hedge(self, foe)
      && Math.abs(foe.x - self.wall_x) <= BRAMBLE.vine.reach
      && dist <= (self.weapon.reach || 0) * 1.05
      && !self.drawing && self.sheathe_t <= 0;
    const swap = (hedge_own || far || in_guard) ? null : ((this.swap_hold > 0 && !stranded) ? null : this.retool(self, dist));
    if (swap !== null && swap !== self.hand_slot) {
      this.want = swap;
      this.swap_hold = RETOOL_HOLD;
      this.mode = 'retool';
      return;
    }

    // THE SEED IS THE TARGET. A bramble he can finish inside a string is not a shield,
    // it is her seed: cut it down and she does not plant again this match. So it is
    // worth more than the body behind it — for every titan, not only for her.
    if (this.siege_want(self, foe, dist)) { this.mode = 'wall'; return; }

    // a body in draw is a body that cannot answer
    const punish = foe.drawing || foe.sheathe_t > 0 || foe.stun > 0.1;

    // THE BODY IS A TARGET TOO. A hand can reach for it instead of the belt, and the
    // clinch is where a surprised or shorter-armed body's steel stops being the answer.
    if (this.grapple_want(self, foe, dist)) { this.mode = 'grapple'; return; }

    // HIS SPENT CUT IS THE DOOR. A body in recovery owns no air, so the frame to be
    // inside it is this one: step into the recovery and cut, rather than trading into
    // his windup. That is aligning from behind — the angle behind the line he has
    // already thrown — and it is the difference between fighting and trading space.
    if (this.open_line(self, foe, dist)) {
      this.press = true;
      this.aim = this.pick_aim(self, foe, dist, w.reach * 1.05);
      this.mode = dist <= w.reach * 1.15 ? 'strike' : 'strike_far';
      return;
    }

    // AN EMPTY BELT IS NOT A DRAW PLAN. `hand_slot < 0` used to mean "go draw" —
    // right for a body with a sheath still on it, wrong for a bare one: with no
    // slots there is nothing to draw and the body stood at the draw's walk
    // range trading fist blows a hand's length outside grapple reach. A body
    // with no belt falls through to the reach it actually has.
    if (self.drawing || (self.hand_slot < 0 && self.slots.length > 0)) { this.mode = 'draw'; }
    // A bow inside its own range is not a bow: the archer has to put it away and
    // fight. This used to fall into 'draw', which with the bow already drawn meant
    // the hand pressed nothing and the fighter stood in the clinch doing nothing.
    else if (w.type === 'bow') { this.mode = (dist > 1.15 || self.lift > 0.2) ? 'shoot' : 'retool'; }
    else if (w.type === 'throw') { this.mode = dist < 5.0 ? 'hurl' : 'close'; }
    else if (this.can_hurl(self, dist)) { this.mode = 'hurl'; }
    else if (self.nova_ready && dist < 2.8 && this.level >= 1 && (punish || this.level === 2)) { this.mode = 'nova'; }
    else if (self.slot && self.slot.joules < w.cut) { this.mode = 'reload'; }
    else {
      const nominal = w.reach * 1.05;
      // A tank with a short weapon does not fight at its own maximum: that is the
      // distance the other weapon was made for. He fights from inside it, and he
      // swings on the way in.
      this.press = foe.weapon.reach > w.reach * 1.12;
      const want = this.level === 0 ? 0.92 : 1.02;
      this.aim = this.pick_aim(self, foe, dist, nominal);
      const reach = nominal;
      if (dist <= reach * (this.press ? 1.15 : want) || (punish && dist < reach * 1.35)) {
        this.mode = this.press || dist <= reach * 1.15 ? 'strike' : 'strike_far';
      } else this.mode = 'close';
    }

    if (this.mode === 'nova' && prev !== 'nova') this.nova_sent = false;

    // a clumsy fighter hesitates — but not a body walking through a polearm, and
    // not without something to hesitate about
    if (this.level === 0 && !this.press && Math.random() < 0.18) this.wait = 0.25;
    if (this.wait > 0 && !this.press) this.mode = 'space';
  }

  // WHEN TO REACH FOR THE BODY. An empty hand has no other line, so inside the arm
  // it takes the body. A hand full of steel only reaches for the body on the two
  // chassis that train it, and only when the clinch is the answer rather than the
  // choice: a punish, or a weapon that cannot answer the range it is standing in.
  grapple_want(self, foe, dist) {
    if (self.grapple || self.ko || self.stun > 0) return false;
    if (!self.grapple_hand(0)) return false;
    // THE PLAN READS THE SCORE. A body behind on the round commits to the
    // clinch earlier — the matchup is the plan, and trailing points is the
    // reason to force the hold instead of waiting for the punish.
    const behind = self.hp < foe.hp * 0.8;
    if (dist > GRAPPLE.reach * (behind ? 1.35 : 1.15)) return false;
    // THE DRAW IS THE ATTACK, NOT A GIVE-AWAY. An empty hand whose steel is
    // a reach away draws into the cut that lands as the blade clears; the
    // grapple used to pre-empt it at any distance, and at the bout's own
    // closing speed the hold arrived 6 cm before the steel - the draw's
    // whole point died in the race (measured, ba-debug's clinch lock: two
    // bouts with no strikes in them). The reach here is the DRAW's own:
    // inside the steel's cleared reach the clinch is the honest answer,
    // outside it the hand draws first. (old->new: the empty hand always
    // grappled -> the empty hand grapples only inside the draw's reach.)
    if (self.hand_slot < 0) {
      const dr = this.iai_hold(self, foe) ? this.iai_reach(self) : 0;
      return !(dist <= dr);
    }
    // A BODY ON THE FLOOR IS THE INVITATION: the mount is the punish.
    const punish = foe.drawing || foe.sheathe_t > 0 || foe.stun > 0.1 || foe.stagger > 0.15
      || foe.down > foe.clock;
    const outranged = (foe.weapon ? foe.weapon.reach : 0) > (self.weapon.reach || 0) * 1.3;
    return !!self.cls.grapple_armed && (punish || outranged);
  }

  // HIS LINE, AS A BODY READS IT. Which hand is committed, how long it has before it
  // arrives, and which side of his own body it has left open. A cut that cannot
  // reach us is not a line to leave: a body that steps out of a cut aimed past it has
  // given the ring away for nothing.
  his_line(self, foe) {
    let best = null;
    for (let i = 0; i < foe.hands.length; i++) {
      const h = foe.hands[i];
      if (h.phase !== 'windup' && h.phase !== 'extend') continue;
      // a cut has to be visible before it can be answered: the first 60 ms of a
      // windup is the body's own decision, not information the other body has
      if (h.phase === 'windup' && h.t < 0.06) continue;
      const wd = WEAPONS[h.weapon] || UNARMED;
      const eta = h.phase === 'extend' ? 0 : Math.max(0, (wd.windup || 0.1) - h.t);
      const reach = (wd.reach || 0.9) * 1.10;
      if (Math.abs(foe.x - self.x) > reach) continue;
      if (!best || eta < best.eta) best = { eta, reach, side: i ? 1 : -1 };
    }
    return best;
  }

  // Has he just thrown a line that is now spent? A cut in recovery owns no air, and
  // a body in its follow-through is the only body in the ring that cannot answer.
  open_line(self, foe, dist) {
    if (self.drawing || self.sheathe_t > 0 || self.hand_slot < 0) return false;
    if (!self.hands_idle || !self.weapon.cut) return false;
    if (dist > self.weapon.reach * 1.35) return false;
    return foe.hands.some((h) => h.phase === 'recover');
  }

  // IS HER OWN HEDGE BETWEEN THEM? The geometry is read in the kite, the trade-from-
  // the-hedge rule and the strike footwork, and reading it in several places is exactly
  // how `wall_between` — the siege's test, on the FOE's wall — ended up standing in
  // for it and made her kite a whole round. One reading, one name.
  her_hedge(self, foe) {
    const wx = self.wall_x;
    if (wx == null || self.wall_lost) return false;
    return (wx - self.x) * (foe.x - wx) > 0;
  }

  // WHEN TO KITE. A wall is worth more as a place than as a bar: with the hedge
  // between them he has to stand at it, so its vines fight him while she waits on the
  // far side, outside his reach. His hands busy — a cut travelling, a draw, a stun — is
  // her one moment to step in, and her own line is banked by the wall if she cuts
  // across it. On his side of the hedge she backs out again while his hands are idle.
  kite_want(self, foe, dist) {
    if (self.wall_x == null || self.wall_hp == null || self.wall_lost) return false;
    if (self.wall_hp <= BRAMBLE.keep) return false;
    // balance is what a CUT needs; footwork is how a body kites, and a walking body is
    // never balanced. Requiring it here made the kite give up mid-step and back away.
    if (self.ko || self.stun > 0 || self.drawing || self.sheathe_t > 0) return false;
    // AN EMPTY HAND IS NOT A KITE, IT IS A RETREAT. She holds the hedge between them to
    // set up her own steel, so the hand has to be armed before standing off is worth it.
    if (self.hand_slot < 0) return false;
    const busy = foe.hands.some((h) => h.phase === 'windup' || h.phase === 'extend')
      || foe.stun > 0.1 || foe.snare > 0.1 || foe.drawing || foe.sheathe_t > 0;
    if (busy) return false;
    if (!this.her_hedge(self, foe)) return true;      // get back behind her own hedge
    if (Math.abs(foe.x - self.wall_x) > BRAMBLE.vine.reach) return false;
    // THE HEDGE IS A PLACE TO TRADE FROM, NOT A PLACE TO WAIT. If her own steel
    // already reaches him from behind the wall, the wall has done its job — his cuts
    // spend themselves on it while hers cross it — and holding off would be a round
    // with no cuts in it. This was the passivity: standing at his reach + 0.35 put her
    // outside every weapon she owns. The hold is only for the range she cannot answer
    // from: walk to the hedge, do not walk at him.
    const steel = self.weapon;
    if (dist <= (steel ? steel.reach : 0) * 1.05) return false;
    // he has to be at the hedge for its vines to be the thing he is fighting
    return Math.abs(foe.x - self.wall_x) <= BRAMBLE.vine.reach;
  }

  // THE BLOOD BANK, AS A TACTIC. A wall is her hp in a second body, and the
  // exchange is exact — one wall point is one hundredth of her bar — so eating it
  // never *makes* hp. It moves hp out of a body the enemy can hit into the body
  // she fights with, and that is only a good trade when she is hurt (below
  // `BRAMBLE.hurt`) and he is not close enough to punish her for standing still.
  //
  // What it does NOT do is spend the wall while whole (`BRAMBLE.whole`): at a full
  // bar the harvest heals nothing and the wall is worth more standing in front of
  // her. And it never spends the last of it (`BRAMBLE.keep`): a wall cut to nothing
  // is a dead seed, not a reclaim.
  //
  // The numbers are balance, so they live in the config with the wall's hp.
  bank_want(self, foe, dist) {
    const whp = self.wall_hp;
    if (whp == null || whp <= 0.5 || self.wall_x == null || self.wall_lost) return false;
    if (self.drawing || self.sheathe_t > 0 || self.ko) return false;
    const bar = self.hp / (self.hp_max || 100);
    if (bar >= BRAMBLE.whole) return false;
    if (bar > BRAMBLE.hurt) return false;
    // nothing left she can take without taking the seed with it
    if (!this.can_eat(self)) return false;
    // he has to be far enough that two cuts are worth taking, and the wall has to
    // have a side she can stand on: a man standing in her bramble is a man her
    // next line has to answer, not a man to turn her back on
    const room = (foe.weapon ? foe.weapon.reach : 1.0) + BRAMBLE.quiet;
    if (dist < room && foe.stun <= 0 && foe.snare <= 0) return false;
    if (Math.abs(foe.x - self.wall_x) < 0.5) return false;
    return true;
  }

  // Can she take one more cut and still leave the bramble standing? This is the
  // whole of the risk in the bank, computed rather than guessed at.
  can_eat(self) {
    const whp = self.wall_hp;
    if (whp == null) return false;
    return self.slots.some((s, i) => {
      const w = WEAPONS[s.id];
      if (!w || !w.wall_bank || s.spent || self.holstered(i)) return false;
      return whp - Math.min(whp, w.harvest * BRAMBLE.drain) >= BRAMBLE.keep;
    });
  }

  // THE RETURN, ASKED FOR. The seed only comes back off a wall that is still alive
  // and burning, so there are three moments to draw the torch:
  //
  //   1. the wall has nothing left she can eat without killing it;
  //   2. it is thin (`BRAMBLE.thin`) and he is close — she cannot stand and cut, so the
  //      choice is the seed now or neither in a second;
  //   3. it is thin, she is whole, and there is room: nothing to eat, but a wall he
  //      will finish, so take the seed and grow a whole one instead.
  reclaim_want(self, foe, dist) {
    if (self.wall_x == null || self.wall_hp == null || self.wall_lost) return false;
    if (self.ko || self.drawing || self.sheathe_t > 0) return false;
    if (this.reclaim_slot(self) === null) return false;
    if (!this.can_eat(self)) return true;
    // he is already inside a string on it: the next blow of the run is the one that
    // kills it, so the torch has to be on its way before that blow lands
    if (this.string_want(self, foe)) return true;
    if (self.wall_hp > BRAMBLE.thin) return false;
    const bar = self.hp / (self.hp_max || 100);
    const room = (foe.weapon ? foe.weapon.reach : 1.0) + BRAMBLE.quiet;
    if (dist < room && foe.stun <= 0 && foe.snare <= 0) return true;
    // burning it costs her the wall until she can plant again, so she only does it
    // with somewhere to put a new one
    return bar >= BRAMBLE.whole && dist > 1.5;
  }

  // THE STRING IS THE CLOCK. A wall he is already into is a wall whose next blow may
  // be the last, and a wall his steel kills is a seed she never gets back — so a live
  // string on a wall that will not survive another blow is a reclaim whether or not
  // she still has room to eat: burning it mid-string is how a combo is denied, and
  // not burning it is how a wall becomes a place to die behind.
  string_want(self, foe) {
    const hits = self.wall_chain || 0;
    if (!hits || self.wall_hp == null) return false;
    const blow = (foe.weapon ? foe.weapon.power : 10) * 0.8
      * (1 + BRAMBLE.chain_power * hits);
    return self.wall_hp <= blow + BRAMBLE.keep;
  }

  // The torch is the only thing that turns a bramble back into a seed.
  reclaim_slot(self) {
    let found = null;
    self.slots.forEach((s, i) => {
      const w = WEAPONS[s.id];
      if (found !== null || !w || !w.burn || s.spent || self.holstered(i)) return;
      found = i;
    });
    return found;
  }

  // What to cut it with: the hook, and only the hook. The rod passes through her own
  // bramble and the whip is her own arm; neither takes its health.
  bank_slot(self) {
    let found = null;
    self.slots.forEach((s, i) => {
      const w = WEAPONS[s.id];
      if (found !== null || !w || !w.wall_bank || s.spent || self.holstered(i)) return;
      found = i;
    });
    return found;
  }

  // How many of a weapon's own blows actually fit inside one chain window. A string is
  // three blows at most and as few as one, and the weapon's cycle says which: a whip
  // (0.42 s a cut) puts two into 0.6 s, a hammer (0.73 s a cut) cannot put two in. This
  // is why a hammer never had a three-blow string to spend on a wall in the first place.
  string_blows(w) {
    const cycle = (w.windup || 0) + (w.extend || 0) + (w.recover || 0);
    if (!(cycle > 0)) return 1;
    return Math.max(1, Math.min(BRAMBLE.chain_len, 1 + Math.floor(BRAMBLE.chain_window / cycle)));
  }

  // IS THE WALL ACTUALLY BETWEEN US? A bramble at her back is not in the way, and a
  // body that cuts a wall its target is standing in front of has turned its own fight
  // into gardening. The wall's x and her x have to be on opposite sides of him.
  wall_between(self, foe) {
    const wx = foe.wall_x;
    if (wx == null) return false;
    return (wx - self.x) * (foe.x - wx) > 0;
  }

  // THE WALL IN THE LANE IS A DOOR, AND IT IS A TARGET. This used to be "a wall he can
  // finish", measured as the whole wall falling inside one string: 26.4 a blow for the
  // hammer, three blows in a window at most, so 80 hp was nobody's job and NOTHING in
  // the ring ever attacked a wall. A body that could not pass one therefore stood
  // against it, walking, unbalanced, unable to swing, for the rest of the round — and
  // the bramble healed while it did. A wall between the two bodies is the only way
  // through, so it is worth the swing whether or not one string ends it; what it costs
  // him is the time she spends hitting him while he does it.
  siege_want(self, foe, dist) {
    if (foe.wall_x == null || foe.wall_hp == null || foe.wall_lost) return false;
    if (self.drawing || self.sheathe_t > 0 || self.ko || self.hand_slot < 0) return false;
    const w = self.weapon;
    if (!w || w.type !== 'blade' || !w.cut) return false;
    if (!this.wall_between(self, foe)) return false;
    return Math.abs(foe.wall_x - self.x) <= w.reach * 1.05;
  }

  // Throwing is a range, not a tactic for its own sake: he throws when the foe is
  // outside the steel, and only while something is left on the belt to hold after
  // the steel leaves his hand.
  can_hurl(self, dist) {
    if (!self.cls.can_throw) return false;
    const w = self.weapon;
    if (!w || w.type !== 'blade' || w.shield) return false;
    // outside his own steel, which is a shorter distance than it sounds: a hammer
    // reaches 1.30 m, so a throw starts as soon as the foe is past the swing — and
    // a polearm's reach is exactly where he cannot answer it at all
    if (dist < w.reach * 1.05) return false;
    // AND NEVER THE LAST BLADE. The board is not an offense: a fighter who throws
    // the belt empty has nothing left but 9 power of shield, which is exactly the
    // clinch the anvil used to spend swinging his own board. Keep one steel edge
    // in reserve and the board goes back to being what it is.
    return self.spare_steel(self.hand_slot);
  }

  // Which hand makes an attacking cut: steel. A board is a line you raise, not a
  // line you swing — it answers a cut in the reflex and it guards — so the attack
  // goes to the hand with an edge in it, and to the board only when the board is
  // the only thing left.
  strike_hand(self) {
    const w0 = self.weapon;
    if (!w0.shield) return 0;
    const off = self.off_slot >= 0 ? WEAPONS[self.slots[self.off_slot].id] : null;
    if (off && !off.shield) return 1;
    // AND NOT WHILE THERE IS STEEL ON THE BELT. A dry blade is still a blade — it comes
    // back on its charge — so a body ramming with its board while it waits is the
    // "fighting with his shield" this rule exists to stop. The board is a line for the
    // body that has nothing else left, not for the body between two charges.
    const steel = self.slots.some((s, i) => {
      const w = WEAPONS[s.id];
      return w && !s.spent && !self.holstered(i) && !w.shield && (w.type === 'blade' || w.type === 'throw');
    });
    return steel ? null : 0;
  }

  pick_aim(self, foe, dist, reach) {
    const w = self.weapon;
    // a thrust owns the inside of a bind, so it is also the answer to a committed foe
    if (foe.hands.some((h) => h.phase === 'windup' || h.phase === 'extend')) return 'thrust';
    // the plate's point is for the seam at arm's length: inside that, a hammer
    // comes down on the body rather than poking at it with the contact a thrust has
    if (dist < reach * 0.55) return 'overhead';
    if (self.cls.ability.id === 'plate') return 'thrust';
    if (w.reach > 1.6) return 'thrust';
    return 'mid';
  }

  // The same QWOP gate the player has: weight first, then the foot, then the stick.
  walk(self, dir) {
    if (self.stun > 0) { this.hold_foot = -1; this.step = { phase: 'idle', t: 0 }; return 0; }
    // THE GAIT OWNS THE FEET. This schedule (shift, lift, swing, plant on
    // hold_foot keys) was the walk before the body had a real one: it lifted
    // feet by key and the leg-drive fallback dragged the chassis after them.
    // The physique's stride is that walk now — measured, it paces the passage
    // at 0.5-0.55 m/s with plants on its own capture plan — and a foot key
    // from this schedule reads as MANUAL down in body.js and physique.js, so
    // every bot ran the legacy shuffle and the gait never fired at all
    // (gaitOn 0 for a whole bout, both titans backing off each other from the
    // bell, the gap 3.1 -> 6.4 m, no line ever in reach). The brain names the
    // direction; the gait schedules the steps. The schedule below stays for
    // dir === 0 only, where it just resets itself.
    if (dir !== 0) return dir;
    // which foot is actually in front is a fact about the stance, not about facing
    const reach0 = (self.feet[0].x - self.x) * self.facing;
    const reach1 = (self.feet[1].x - self.x) * self.facing;
    const front = reach1 >= reach0 ? 1 : 0;
    const rear = 1 - front;

    if (this.step.phase === 'idle') {
      if (dir === 0) { this.hold_foot = -1; return 0; }
      if (this.step_side === null) this.step_side = rear;
      this.step = { phase: 'shift', t: 0 };
    }
    this.step.t += WORLD.dt;

    const foot = this.step_side === null ? rear : this.step_side;
    // weight is world-side based: +1 loads feet[1] (side +1), −1 loads feet[0]
    const stance = 1 - foot;
    const shift_dir = stance === 1 ? 1 : -1;

    if (this.step.phase === 'shift') {
      this.hold_foot = -1;
      // WHICH FOOT CARRIES THE WEIGHT IS NOT A COMPASS. `shift_dir` is body-local:
      // +1 loads feet[1], whichever way the body is facing. It used to be returned
      // as the stick's world direction, so a body facing +x travelled forward while
      // it loaded and a body facing −x travelled BACKWARD and leaned away from the
      // fight — the left spawn got half a step and a lean out of every gait cycle,
      // won the first exchange, and a mirror came out 100–0. The weight goes out on
      // its own channel now; the stick stays 0 while the body loads.
      this.wcmd = shift_dir;
      if (self.load(self.feet[foot]) < 0.32 || this.step.t > 0.5) { this.step.phase = 'lift'; this.step.t = 0; }
      // NO TRAVEL WHILE THE LOAD MOVES. The foot that is about to lift carries no
      // weight, so the chassis is not yet under itself: this is the beat where a body
      // plants, never one where it walks. (The body used to read this as the stick and
      // travel in `shift_dir` — forward for a right-facing body, backward for a
      // left-facing one. See the settle floor in body.js, which holds the pelvis still
      // for this one beat instead.)
      return 0;
    }
    if (this.step.phase === 'lift') {
      this.hold_foot = foot;
      if (!self.feet[foot].planted) { this.step.phase = 'swing'; this.step.t = 0; }
      else if (this.step.t > 0.45) { this.step.phase = 'idle'; this.hold_foot = -1; }
      return 0;
    }
    if (this.step.phase === 'swing') {
      this.hold_foot = foot;
      if (this.step.t > 0.26) this.step.phase = 'plant';
      return dir;
    }
    if (this.step.phase === 'plant') {
      this.step = { phase: 'idle', t: 0 };
      this.hold_foot = -1;
      this.step_side = foot === rear ? front : rear;
      return 0;
    }
    return 0;
  }
}
