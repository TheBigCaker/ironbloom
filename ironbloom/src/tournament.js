// The bracket. Eight weapon cultures, three rounds, one survivor.
//
// Every match you are not in is played out by the same simulation, so the bracket
// is honest: the halberd loses because the halberd lost, not because of a dice roll.

import { CLASSES, STAGES } from './config.js';
import { simulate } from './match.js';

export const ROUND_NAMES = ['SEMIFINAL', 'FINAL', 'FINAL'];

export class Tournament {
  constructor(player, { level = 1 } = {}) {
    this.player = player;
    const all = CLASSES.map((_, i) => i);
    const rest = all.filter((i) => i !== player);
    // a fixed rotation seeded by the pick, so different fighters meet different brackets
    const rot = (player * 3) % rest.length;
    const ordered = rest.slice(rot).concat(rest.slice(0, rot));
    this.alive = [player, ...ordered];
    this.round = 0;
    this.level = level;
    this.history = [];
    this.finished = false;
    this.champion = null;
    this.defeated = false;
  }

  get opponent() { return this.alive.length > 1 ? this.alive[1] : null; }
  get round_name() { return ROUND_NAMES[this.round] || 'THE RING'; }
  get stage() { return STAGES[this.round % STAGES.length]; }
  level_for_round() { return Math.min(2, 1 + this.round); }

  // called with the result of the player's own match
  report(player_won) {
    if (!player_won) {
      this.finished = true;
      this.defeated = true;
      this.history.push({ round: this.round, foe: this.opponent, won: false });
      return 'defeat';
    }
    this.history.push({ round: this.round, foe: this.opponent, won: true });

    const next = [];
    for (let i = 0; i < this.alive.length; i += 2) {
      const x = this.alive[i];
      const y = this.alive[i + 1];
      if (x === this.player || y === this.player) next.push(this.player);
      else next.push(simulate(x, y, this.level_for_round()).winner);
    }

    this.alive = [this.player, ...next.filter((i) => i !== this.player)];
    this.round++;

    if (this.alive.length === 1) {
      this.finished = true;
      this.champion = this.player;
      return 'champion';
    }
    return 'continue';
  }

  retry() {
    this.finished = false;
    this.defeated = false;
  }
}

export { CLASSES };
