// chem.js — the Somynence 48-Chemistry ODE kernel.
//
// Ported line-for-line from `tap_somynence_48_sim.py` (Copyright (c) 2026 David
// Baker (Delta Vector) and the Sol Mech R&D team, BSL 1.1). The maths is kept
// verbatim on purpose: same species order, same setpoints, same golden-ratio
// rates, same coupling terms, same Euler step, same order of operations. That is
// what lets `tools/chem-probe.mjs` diff this against the Python's own output on
// every one of the 48 species at every step and find nothing.
//
// Rules for editing this file:
//   * no Math.random() — ever. Two bodies must be able to run this kernel and
//     stay bit-identical, or mirrors stop being mirrors.
//   * indices are 1-based (C1..C48) with index 0 unused, exactly like the
//     source, so a diff against the Python line reads the same on both sides.
//   * nothing here knows what a fighter is. It takes a bag of inputs and gives
//     back concentrations, eight clusters, six functions, four axes and the
//     action value. Wiring it into a body is somebody else's job.

export const PHI = (1 + Math.sqrt(5)) / 2;
export const PHI_INV2 = PHI ** -2; //  0.381966  fast
export const PHI_INV4 = PHI ** -4; //  0.145898
export const PHI_INV6 = PHI ** -6; //  0.055728
export const PHI_INV8 = PHI ** -8; //  0.021286  slow / very persistent

// The 48 species, in their four layers. Order is the array index minus one.
export const CHEMICALS = [
  // A. Fuel, Gas, and Substrate (1-6)
  'Protein', 'Fat', 'Carbohydrate', 'Water', 'Oxygen', 'CarbonDioxide',
  // B. Catecholamine, Stress, and Salience (7-18)
  'Dopamine', 'Adrenaline', 'Cortisol', 'Testosterone', 'Estrogen', 'Progesterone',
  'Serotonin', 'GABA', 'Oxytocin', 'Acetylcholine', 'Anandamide', 'Glutamate',
  // C. Metabolic and Endocrine Energy (19-38)
  'ATP', 'Insulin', 'Glucagon', 'Norepinephrine', 'Aldosterone', 'ADH_Vasopressin',
  'EPO', 'Ghrelin', 'Leptin', 'Histamine', 'Endorphins', 'GrowthHormone',
  'DHEA', 'Pregnenolone', 'Prolactin', 'Cytokines', 'NitricOxide', 'Melatonin',
  'Orexin', 'Adenosine',
  // D. Electrolyte, Thyroid, and Pressure Regulation (39-48)
  'Sodium', 'Potassium', 'Calcium', 'Magnesium', 'TRH', 'TSH', 'T3', 'T4',
  'Renin', 'AngiotensinII',
];

// name -> 1-based index, for consumers that want to read a species by name
export const CHEM_INDEX = Object.fromEntries(CHEMICALS.map((n, i) => [n, i + 1]));

export const CHEM_LAYERS = [
  { name: 'A. Fuel, Gas, and Substrate', from: 1, to: 6 },
  { name: 'B. Catecholamine, Stress, and Salience', from: 7, to: 18 },
  { name: 'C. Metabolic and Endocrine Energy', from: 19, to: 38 },
  { name: 'D. Electrolyte, Thyroid, and Pressure', from: 39, to: 48 },
];

const clamp = (v, lo = 0, hi = 1) => (v < lo ? lo : v > hi ? hi : v);

// Every knob in one place so a scenario can be reproduced from a config rather
// than from prose. Defaults are the source's `.get(key, default)` defaults.
export const CHEM_INPUT_DEFAULTS = {
  Threat: 0.0,
  Reward: 0.0,
  Novelty: 0.0,
  ActivityDemand: 0.0,
  BreathDrive: 0.1,
  SleepPressure: 0.0,
  CircadianDay: 1.0,
  CircadianNight: 0.0,
  SocialSafety: 1.0,
  InflammatoryLoad: 0.0,
  PainLoad: 0.0,
  HydrationInput: 0.1,
  NutritionInput: 0.1,
  ProteinInput: 0.0,
  HeatLoad: 0.0,
  SexCue: 0.0,
  FocusedTraining: 0.0,
  MotorPrecisionDemand: 0.0,
};

export class Chem {
  constructor() {
    // 1-indexed, index 0 unused, doubles (the Python's floats are doubles too)
    this.C = new Float64Array(49);
    this.setpoints = new Float64Array(49);
    this.alpha = new Float64Array(49);
    this.delta = new Float64Array(49);
    this._dc = new Float64Array(49);

    // the last step's readout, so consumers never have to re-derive it
    this.metrics = null;
    // collapse is diagnosed, not enforced: this flag says the master equation
    // crossed into its destructive branch on the last step. Nothing in here acts
    // on it yet — wiring it into a body is a later phase.
    this.collapsed = false;
    this.collapseSteps = 0;
    this.time = 0;

    for (let i = 1; i <= 48; i++) {
      this.setpoints[i] = 1.0;
      this.C[i] = 1.0;

      // Restorative (alpha) and decay (delta) rates, scaled by TAP class
      if (i === 8 || i === 9 || i === 22 || i === 28) {
        // fast stress systems: Adrenaline, Cortisol, Norepinephrine, Histamine
        this.alpha[i] = PHI_INV2; // ~0.382
        this.delta[i] = PHI_INV4; // ~0.146 fast recovery clearing
      } else if (i === 1 || i === 2 || i === 3 || i === 13 || i === 14 || i === 15) {
        // slow structural systems: Protein, Fat, Carbohydrate, Serotonin, GABA, Oxytocin
        this.alpha[i] = PHI_INV8; // ~0.021
        this.delta[i] = PHI_INV8; // ~0.021 very persistent
      } else {
        this.alpha[i] = PHI_INV4; // ~0.146
        this.delta[i] = PHI_INV6; // ~0.056
      }
    }

    // realistic baselines, verbatim from the source
    this.setpoints[4] = 70.0; this.C[4] = 70.0; // Water volume
    this.setpoints[39] = 140.0; this.C[39] = 140.0; // Sodium (mEq/L)
    this.setpoints[40] = 4.5; this.C[40] = 4.5; // Potassium (mEq/L)
    this.setpoints[41] = 2.4; this.C[41] = 2.4; // Calcium (mmol/L)
    this.setpoints[42] = 1.0; this.C[42] = 1.0; // Magnesium (mmol/L)
  }

  // exact copy of the state (for the symmetry probe and for rewinds)
  clone() {
    const k = new Chem();
    k.C.set(this.C);
    k.setpoints.set(this.setpoints);
    k.alpha.set(this.alpha);
    k.delta.set(this.delta);
    k.collapsed = this.collapsed;
    k.collapseSteps = this.collapseSteps;
    k.time = this.time;
    return k;
  }

  // one Euler step. Returns the readout (clusters, functions, axes, action).
  step(dt, inputs = {}) {
    const inp = inputs;
    const g = (k) => (inp[k] === undefined ? CHEM_INPUT_DEFAULTS[k] : inp[k]);

    const threat = g('Threat');
    const reward = g('Reward');
    const novelty = g('Novelty');
    const activity_demand = g('ActivityDemand');
    const breath_drive = g('BreathDrive');
    const sleep_pressure = g('SleepPressure');
    const circadian_day = g('CircadianDay');
    const circadian_night = g('CircadianNight');
    const social_safety = g('SocialSafety');
    const inflammatory_load = g('InflammatoryLoad');
    const pain_load = g('PainLoad');
    const hydration_input = g('HydrationInput');
    const nutrition_input = g('NutritionInput');
    const protein_input = g('ProteinInput');
    const heat_load = g('HeatLoad');
    const sex_cue = g('SexCue');
    const focused_training = g('FocusedTraining');
    const motor_precision_demand = g('MotorPrecisionDemand');

    const c = this.C;
    const protein = c[1], fat = c[2], carbo = c[3], water = c[4], oxygen = c[5], co2 = c[6];
    const dopamine = c[7], adrenaline = c[8], cortisol = c[9], testosterone = c[10];
    const estrogen = c[11], progesterone = c[12];
    const serotonin = c[13], gaba = c[14], oxytocin = c[15], acetylcholine = c[16];
    const anandamide = c[17], glutamate = c[18];
    const atp = c[19], insulin = c[20], glucagon = c[21], norepinephrine = c[22];
    const aldosterone = c[23], adh = c[24];
    const epo = c[25], ghrelin = c[26], leptin = c[27], histamine = c[28];
    const endorphins = c[29], gh = c[30];
    const dhea = c[31], pregnenolone = c[32], prolactin = c[33], cytokines = c[34];
    const nitric_oxide = c[35], melatonin = c[36];
    const orexin = c[37], adenosine = c[38];
    const sodium = c[39], potassium = c[40], calcium = c[41], magnesium = c[42];
    const trh = c[43], tsh = c[44], t3 = c[45], t4 = c[46];
    const renin = c[47], angiotensin = c[48];

    // ---- clusters (verbatim from the specification) -------------------------
    const e_met = clamp(
      0.20 * atp + 0.10 * oxygen + 0.08 * carbo + 0.08 * fat + 0.06 * t3 +
      0.05 * t4 + 0.05 * magnesium + 0.04 * water + 0.03 * potassium -
      0.10 * cortisol - 0.08 * cytokines - 0.08 * adenosine,
    );
    const d_drv = clamp(
      0.22 * dopamine + 0.12 * acetylcholine + 0.10 * orexin +
      0.08 * norepinephrine + 0.06 * testosterone - 0.10 * prolactin - 0.08 * adenosine,
    );
    const g_inh = clamp(
      0.24 * gaba + 0.10 * progesterone + 0.08 * magnesium +
      0.08 * anandamide + 0.06 * breath_drive - 0.14 * glutamate -
      0.08 * histamine - 0.06 * threat,
    );
    const s_stab = clamp(
      0.26 * serotonin + 0.08 * oxytocin + 0.06 * melatonin +
      0.05 * magnesium + 0.05 * dhea - 0.12 * cortisol -
      0.08 * cytokines - 0.06 * norepinephrine,
    );
    const o_bond = clamp(
      0.30 * oxytocin + 0.10 * estrogen + 0.08 * serotonin +
      0.06 * progesterone + 0.05 * endorphins - 0.12 * threat - 0.08 * cortisol,
    );
    const c_str = clamp(
      0.26 * cortisol + 0.14 * norepinephrine + 0.10 * adrenaline +
      0.10 * histamine + 0.10 * cytokines + 0.06 * angiotensin -
      0.10 * oxytocin - 0.08 * gaba - 0.08 * dhea - 0.08 * breath_drive,
    );
    const a_arous = clamp(
      0.20 * norepinephrine + 0.18 * adrenaline + 0.12 * orexin +
      0.08 * dopamine + 0.06 * histamine - 0.12 * gaba -
      0.10 * melatonin - 0.08 * adenosine,
    );
    const b_body = clamp(
      0.18 * breath_drive + 0.12 * water / 70.0 + 0.10 * magnesium +
      0.08 * sodium / 140.0 + 0.08 * potassium / 4.5 + 0.08 * nitric_oxide +
      0.08 * oxygen + 0.06 * calcium / 2.4 + 0.06 * melatonin -
      0.12 * cortisol - 0.10 * cytokines - 0.08 * pain_load,
    );

    // ---- functions ----------------------------------------------------------
    const m_func = clamp(0.45 * e_met + 0.20 * b_body - 0.15 * c_str + 0.10 * t3 + 0.10 * atp);
    const v_func = clamp(
      0.35 * b_body + 0.20 * g_inh + 0.15 * o_bond + 0.10 * nitric_oxide -
      0.20 * a_arous - 0.10 * c_str,
    );
    const h_func = clamp(
      0.20 * testosterone + 0.15 * estrogen + 0.15 * progesterone +
      0.10 * dhea + 0.10 * pregnenolone + 0.10 * gh - 0.15 * cortisol - 0.05 * cytokines,
    );
    const n_func = clamp(
      0.30 * g_inh + 0.20 * s_stab + 0.15 * acetylcholine + 0.10 * magnesium - 0.10 * a_arous,
    );
    const e_func = clamp(
      0.28 * d_drv + 0.18 * a_arous + 0.10 * acetylcholine + 0.08 * orexin +
      0.08 * atp - 0.15 * c_str - 0.10 * adenosine,
    );
    const c_func = clamp(
      0.28 * s_stab + 0.18 * o_bond + 0.14 * g_inh + 0.10 * serotonin +
      0.08 * breath_drive - 0.18 * c_str - 0.12 * threat,
    );

    // ---- resource pool R (precursors) --------------------------------------
    const dr_dt =
      +0.18 * o_bond + 0.12 * e_met + 0.10 * b_body + 0.08 * s_stab -
      0.10 * c_str - 0.08 * a_arous - 0.08 * pain_load;

    // ---- the grand unified master equation ---------------------------------
    const numerator = ((dopamine + testosterone) * acetylcholine) * oxytocin;
    const denominator = serotonin + (gaba * anandamide) - cortisol;
    let action_a;
    if (denominator <= 0.02) {
      // boundary collapse: the reaction inverts. Diagnostic for now — the flag
      // is recorded, nothing downstream is allowed to act on it yet.
      action_a = glutamate * (numerator / 0.02) * -1.0;
      this.collapsed = true;
      this.collapseSteps++;
    } else {
      action_a = glutamate * (numerator / denominator);
      this.collapsed = false;
    }

    // ---- 4-axis projections -------------------------------------------------
    const o_axis =
      +0.30 * c_func + 0.20 * h_func + 0.15 * v_func + 0.10 * o_bond -
      0.20 * c_str - 0.10 * threat;
    const z_axis =
      +0.30 * v_func + 0.25 * m_func + 0.15 * b_body + 0.10 * breath_drive -
      0.20 * a_arous - 0.10 * pain_load;
    const y_axis = +0.28 * c_func + 0.18 * n_func + 0.10 * s_stab - 0.18 * threat;
    const x_axis =
      +0.30 * e_func + 0.20 * d_drv + 0.10 * a_arous + 0.10 * acetylcholine -
      0.15 * c_str - 0.10 * adenosine;

    // ---- derived products used by the couplings ----------------------------
    const metabolic_heat = atp * (t3 + t4);
    const sleep_quality = melatonin * gh;
    const recovery_success = Math.max(0.1, 1.0 - c_str);

    // ---- couplings ----------------------------------------------------------
    const dc = this._dc;
    const al = this.alpha;
    const de = this.delta;
    const sp = this.setpoints;

    // C1-C6: substrate
    dc[1] = al[1] * (sp[1] - protein) + 0.1 * protein_input + 0.05 * gh + 0.05 * testosterone - 0.05 * cortisol - 0.05 * inflammatory_load - de[1] * protein;
    dc[2] = al[2] * (sp[2] - fat) + 0.1 * nutrition_input + 0.05 * insulin + 0.02 * leptin - 0.05 * glucagon - 0.05 * norepinephrine - 0.05 * activity_demand - de[2] * fat;
    dc[3] = al[3] * (sp[3] - carbo) + 0.1 * nutrition_input + 0.05 * glucagon - 0.05 * insulin - 0.05 * activity_demand - 0.02 * orexin - de[3] * carbo;
    dc[4] = al[4] * (sp[4] - water) + 1.0 * hydration_input + 0.5 * adh + 0.5 * aldosterone - 0.2 * heat_load - 0.2 * activity_demand - de[4] * water;
    dc[5] = al[5] * (sp[5] - oxygen) + 0.5 * breath_drive + 0.1 * epo + 0.1 * nitric_oxide - 0.2 * activity_demand - 0.1 * co2 - de[5] * oxygen;
    dc[6] = al[6] * (sp[6] - co2) + 0.2 * activity_demand + 0.1 * metabolic_heat - 0.2 * breath_drive - 0.1 * oxygen - de[6] * co2;

    // C7-C18: salience
    dc[7] = al[7] * (sp[7] - dopamine) + 0.2 * reward + 0.2 * novelty + 0.1 * acetylcholine + 0.1 * norepinephrine - 0.1 * cortisol - 0.05 * prolactin - 0.1 * adenosine + 0.05 * recovery_success - de[7] * dopamine;
    dc[8] = al[8] * (sp[8] - adrenaline) + 0.3 * threat + 0.1 * pain_load + 0.1 * heat_load + 0.1 * norepinephrine - 0.1 * gaba - 0.1 * oxytocin - 0.1 * breath_drive - de[8] * adrenaline;
    dc[9] = al[9] * (sp[9] - cortisol) + 0.3 * threat + 0.1 * inflammatory_load + 0.1 * pain_load + 0.1 * norepinephrine + 0.05 * histamine - 0.1 * gaba - 0.1 * oxytocin - 0.05 * dhea - 0.1 * breath_drive - 0.05 * b_body - de[9] * cortisol;
    dc[10] = al[10] * (sp[10] - testosterone) + 0.1 * recovery_success + 0.05 * protein + 0.1 * sleep_quality + 0.1 * sex_cue - 0.1 * cortisol - 0.05 * cytokines - de[10] * testosterone;
    dc[11] = al[11] * (sp[11] - estrogen) + 0.05 * nutrition_input + 0.05 * social_safety + 0.05 * progesterone - 0.1 * cortisol - 0.05 * inflammatory_load - de[11] * estrogen;
    dc[12] = al[12] * (sp[12] - progesterone) + 0.1 * pregnenolone + 0.05 * social_safety + 0.05 * melatonin - 0.1 * cortisol - 0.05 * inflammatory_load - de[12] * progesterone;
    dc[13] = al[13] * (sp[13] - serotonin) + 0.1 * social_safety + 0.1 * oxytocin + 0.1 * circadian_day + 0.05 * magnesium - 0.1 * cortisol - 0.05 * inflammatory_load - 0.05 * adenosine + 0.05 * recovery_success - de[13] * serotonin;
    dc[14] = al[14] * (sp[14] - gaba) + 0.05 * magnesium + 0.05 * progesterone + 0.1 * breath_drive + 0.05 * serotonin - 0.1 * glutamate - 0.1 * threat - 0.05 * histamine + 0.05 * b_body - de[14] * gaba;
    // note: the source adds social_safety twice here. Kept verbatim on purpose.
    dc[15] = al[15] * (sp[15] - oxytocin) + 0.2 * social_safety + 0.2 * social_safety + 0.1 * breath_drive + 0.05 * estrogen - 0.1 * threat - 0.1 * cortisol - de[15] * oxytocin;
    dc[16] = al[16] * (sp[16] - acetylcholine) + 0.2 * focused_training + 0.1 * motor_precision_demand + 0.1 * breath_drive - 0.05 * sleep_pressure - 0.05 * cortisol - de[16] * acetylcholine;
    dc[17] = al[17] * (sp[17] - anandamide) + 0.1 * endorphins + 0.1 * breath_drive + 0.1 * oxytocin - 0.1 * cortisol - 0.05 * inflammatory_load - de[17] * anandamide;
    dc[18] = al[18] * (sp[18] - glutamate) + 0.2 * focused_training + 0.1 * novelty + 0.1 * threat + 0.1 * acetylcholine - 0.1 * gaba - 0.05 * magnesium - 0.05 * sleep_pressure - de[18] * glutamate;

    // C19-C38: metabolic
    dc[19] = al[19] * (sp[19] - atp) + 0.1 * oxygen + 0.1 * carbo + 0.1 * fat + 0.05 * t3 + 0.05 * t4 + 0.05 * magnesium - 0.2 * activity_demand - 0.1 * cortisol - 0.05 * cytokines + 0.05 * recovery_success - de[19] * atp;
    dc[20] = al[20] * (sp[20] - insulin) + 0.2 * carbo + 0.05 * leptin - 0.1 * glucagon - 0.1 * adrenaline - 0.1 * cortisol - de[20] * insulin;
    dc[21] = al[21] * (sp[21] - glucagon) + 0.2 * Math.max(0.0, 1.0 - carbo) + 0.1 * adrenaline + 0.1 * cortisol - 0.1 * insulin - de[21] * glucagon;
    dc[22] = al[22] * (sp[22] - norepinephrine) + 0.2 * threat + 0.1 * novelty + 0.1 * orexin + 0.05 * histamine - 0.1 * gaba - 0.1 * oxytocin - 0.1 * breath_drive - de[22] * norepinephrine;
    dc[23] = al[23] * (sp[23] - aldosterone) + 0.1 * angiotensin + 0.1 * Math.max(0.0, 140.0 - sodium) + 0.1 * Math.max(0.0, 70.0 - water) - 0.05 * water - de[23] * aldosterone;
    dc[24] = al[24] * (sp[24] - adh) + 0.2 * Math.max(0.0, 70.0 - water) + 0.1 * angiotensin + 0.1 * threat - 0.1 * water - de[24] * adh;
    dc[25] = al[25] * (sp[25] - epo) + 0.1 * Math.max(0.0, 1.0 - oxygen) + 0.1 * activity_demand - 0.05 * inflammatory_load - de[25] * epo;
    dc[26] = al[26] * (sp[26] - ghrelin) + 0.2 * Math.max(0.0, 1.0 - carbo) + 0.1 * adenosine + 0.1 * cortisol - 0.1 * leptin - 0.1 * insulin - de[26] * ghrelin;
    dc[27] = al[27] * (sp[27] - leptin) + 0.1 * fat + 0.05 * insulin - 0.05 * adenosine - 0.05 * cortisol - de[27] * leptin;
    dc[28] = al[28] * (sp[28] - histamine) + 0.2 * inflammatory_load + 0.1 * threat + 0.1 * circadian_day - 0.1 * gaba - 0.1 * melatonin - de[28] * histamine;
    dc[29] = al[29] * (sp[29] - endorphins) + 0.2 * activity_demand + 0.1 * pain_load + 0.1 * breath_drive - 0.1 * cortisol - de[29] * endorphins;
    dc[30] = al[30] * (sp[30] - gh) + 0.2 * sleep_quality + 0.1 * recovery_success + 0.05 * protein - 0.1 * cortisol - 0.05 * Math.max(0.0, insulin - 1.0) - de[30] * gh;
    dc[31] = al[31] * (sp[31] - dhea) + 0.1 * recovery_success + 0.05 * sleep_quality + 0.05 * testosterone - 0.1 * cortisol - 0.1 * threat - de[31] * dhea;
    dc[32] = al[32] * (sp[32] - pregnenolone) + 0.1 * recovery_success + 0.05 * fat - 0.1 * threat - 0.1 * cortisol - de[32] * pregnenolone;
    dc[33] = al[33] * (sp[33] - prolactin) + 0.1 * melatonin + 0.1 * cortisol - 0.1 * dopamine - de[33] * prolactin;
    dc[34] = al[34] * (sp[34] - cytokines) + 0.2 * inflammatory_load + 0.1 * pain_load + 0.1 * cortisol + 0.1 * adenosine - 0.1 * oxytocin - 0.05 * dhea - 0.05 * endorphins - de[34] * cytokines;
    dc[35] = al[35] * (sp[35] - nitric_oxide) + 0.1 * breath_drive + 0.1 * activity_demand + 0.1 * oxytocin + 0.05 * gaba - 0.1 * cortisol - 0.05 * inflammatory_load - de[35] * nitric_oxide;
    dc[36] = al[36] * (sp[36] - melatonin) + 0.3 * circadian_night + 0.1 * serotonin - 0.1 * circadian_day - 0.05 * histamine - 0.05 * orexin - de[36] * melatonin;
    dc[37] = al[37] * (sp[37] - orexin) + 0.2 * circadian_day + 0.1 * novelty + 0.1 * ghrelin + 0.1 * norepinephrine - 0.1 * melatonin - 0.1 * adenosine - de[37] * orexin;
    dc[38] = al[38] * (sp[38] - adenosine) + 0.2 * circadian_day + 0.1 * activity_demand - 0.1 * sleep_quality - de[38] * adenosine;

    // C39-C48: electrolyte, thyroid, pressure
    dc[39] = al[39] * (sp[39] - sodium) + 0.5 * hydration_input + 0.2 * aldosterone - 0.1 * activity_demand - 0.05 * water - de[39] * sodium;
    dc[40] = al[40] * (sp[40] - potassium) + 0.1 * nutrition_input + 0.05 * atp - 0.05 * insulin - 0.05 * cortisol - de[40] * potassium;
    dc[41] = al[41] * (sp[41] - calcium) + 0.1 * nutrition_input - 0.05 * cortisol - 0.05 * inflammatory_load - de[41] * calcium;
    dc[42] = al[42] * (sp[42] - magnesium) + 0.1 * nutrition_input + 0.05 * recovery_success - 0.05 * cortisol - 0.05 * activity_demand - de[42] * magnesium;
    dc[43] = al[43] * (sp[43] - trh) + 0.1 * circadian_day + 0.1 * Math.max(0.0, 1.0 - atp) - 0.05 * cortisol - 0.05 * inflammatory_load - de[43] * trh;
    dc[44] = al[44] * (sp[44] - tsh) + 0.1 * trh - 0.05 * t3 - 0.05 * t4 - 0.05 * cortisol - de[44] * tsh;
    dc[45] = al[45] * (sp[45] - t3) + 0.1 * tsh + 0.05 * magnesium - 0.05 * cortisol - 0.05 * cytokines - de[45] * t3;
    dc[46] = al[46] * (sp[46] - t4) + 0.1 * tsh - 0.05 * t3 - 0.05 * cortisol - 0.05 * cytokines - de[46] * t4;
    dc[47] = al[47] * (sp[47] - renin) + 0.1 * Math.max(0.0, 70.0 - water) + 0.05 * nitric_oxide + 0.05 * norepinephrine - 0.05 * water - 0.05 * sodium / 140.0 - de[47] * renin;
    dc[48] = al[48] * (sp[48] - angiotensin) + 0.1 * renin + 0.1 * Math.max(0.0, 70.0 - water) + 0.05 * norepinephrine - 0.05 * nitric_oxide - 0.05 * water - de[48] * angiotensin;

    // ---- Euler update, clamped at zero ------------------------------------
    for (let i = 1; i <= 48; i++) {
      this.C[i] += dc[i] * dt;
      if (this.C[i] < 0.0) this.C[i] = 0.0;
    }
    this.time += dt;

    this.metrics = {
      action_a, e_met, d_drv, g_inh, s_stab, o_bond, c_str, a_arous, b_body,
      m_func, v_func, h_func, n_func, e_func, c_func,
      o_axis, z_axis, y_axis, x_axis,
      numerator, denominator,
      R: dr_dt * dt,
      collapsed: this.collapsed,
    };
    return this.metrics;
  }

  // a species by name or by 1-based index
  get(name) {
    const i = typeof name === 'number' ? name : CHEM_INDEX[name];
    return i ? this.C[i] : NaN;
  }

  // ---- hydrostatia -------------------------------------------------------
  // What the fluid column is doing, read straight off the species. Every value is
  // 1.0 at the kernel's own baseline, so a body at rest is untouched by this being
  // wired in; what moves it is hydration, osmolality, cortisol and ATP.
  //
  //   pressure    the hydrostatic head the fascia is holding up (water x osmolality)
  //   compliance  how much the sheets give: hydrated and mineralised gives, a
  //               cortisol-tight or magnesium-starved one does not
  //   tension     resting fascial tonus: sympathetic drive up, GABA and Mg down
  //   supply      what the vessel beds can deliver: ATP, NO, oxygen and ADH up,
  //               cortisol, adenosine and cytokines down
  //
  // Every term is a DEVIATION FROM BASELINE IN THE DIRECTION THAT MEANS SOMETHING,
  // which is why a body at rest reads exactly 1.0/1.0/1.0/1.0 and a walk costs
  // nothing: ATP above baseline is not extra blood, and adenosine below baseline is
  // not a bonus. Only deficits bite. (Falling adenosine scored as a supply gain in
  // the first cut of this, and a plain walk lost two per cent of its documented
  // speed to the arithmetic rather than to any physiology.)
  hydro() {
    const c = this.C;
    const w = c[4] / 70.0;        // 1.0 at baseline
    const osmol = 0.75 * (c[39] / 140.0) + 0.25 * (c[40] / 4.5);
    const pressure = w * (0.7 * osmol + 0.3);

    const dry = Math.max(0, 1 - w);
    const mg_low = Math.max(0, 1 - c[42]);
    const cortisol = Math.max(0, c[9] - 1);

    // a hydrated, magnesium-replete sheet gives; a dry or cortisol-tight one does not
    const compliance = 1 - 0.60 * cortisol - 0.50 * mg_low - 0.40 * dry;

    // resting tone climbs with the sympathetic species and falls when GABA does.
    // The coefficients are deliberately smaller than the source's 0.35/0.25/0.20:
    // at those values an ordinary exchange (a dozen strikes in three seconds, each
    // a bolus of 0.16) drove the reading into its 2.0 ceiling within the first
    // few hits, and it then sat there in every measurement for the rest of the
    // fight — a clamp reached on contact carries no information.
    const tension =
      1 + 0.15 * Math.max(0, c[8] - 1) + 0.10 * Math.max(0, c[22] - 1) +
      0.08 * Math.max(0, c[28] - 1) - 0.25 * Math.max(0, 1 - c[14]);

    // what the beds can deliver: out of ATP, out of oxygen, short of pressure,
    // inflamed, or shut down by cortisol and adenosine
    const supply =
      1 - 0.50 * Math.max(0, 1 - c[19]) - 0.30 * Math.max(0, 1 - c[5]) -
      0.30 * Math.max(0, 1 - pressure) - 0.25 * cortisol -
      0.20 * Math.max(0, c[34] - 1) - 0.15 * Math.max(0, c[38] - 1);

    return {
      volume: clamp(w, 0.4, 1.5),
      pressure: clamp(pressure, 0.35, 1.8),
      compliance: clamp(compliance, 0.15, 1.0),
      // 2.6, not 2.0: with the coefficients above a hard exchange peaks near
      // 1.8, so the ceiling is headroom for a genuinely overdriven body rather
      // than a wall ordinary strikes lean on
      tension: clamp(tension, 0.35, 2.6),
      supply: clamp(supply, 0.35, 1.2),
    };
  }

  // the 48 as a plain object, for diagnostics only (never per frame)
  dump() {
    const out = {};
    for (let i = 1; i <= 48; i++) out[CHEMICALS[i - 1]] = +this.C[i].toFixed(6);
    return out;
  }
}

export default Chem;
