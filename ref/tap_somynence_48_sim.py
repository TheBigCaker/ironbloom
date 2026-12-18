# Copyright (c) 2026 David Baker (Delta Vector) and the Sol Mech R&D team.
# Licensed under the Business Source License 1.1 (BSL 1.1). See LICENSE.md in the project root for license information.

# -*- coding: utf-8 -*-
"""
tap_somynence_48_sim.py
======================
Upgraded TAP Biochemistry Simulator implementing the Somynence 48-Chemistry ODE System.
Models coupled non-linear endocrine, salience, metabolic, and electrolyte equations.
Uses Golden Ratio scaling constants from science_constants.py.
Runs three test scenarios: Threat/Combat, Active Reset, and Proactive Tensegrity.
"""

import os
import json
import math
import cygemm.snumblits
from science_constants import PHI, PHI_INV4

# Derived time decay rates and constants based on Golden Ratio scaling
PHI_INV8 = PHI ** -8
PHI_INV2 = PHI ** -2
PHI_INV6 = PHI ** -6

# 48 Chemical Names
CHEMICALS = [
    # A. Fuel, Gas, and Substrate (1-6)
    "Protein", "Fat", "Carbohydrate", "Water", "Oxygen", "CarbonDioxide",
    # B. Catecholamine, Stress, and Salience (7-18)
    "Dopamine", "Adrenaline", "Cortisol", "Testosterone", "Estrogen", "Progesterone",
    "Serotonin", "GABA", "Oxytocin", "Acetylcholine", "Anandamide", "Glutamate",
    # C. Metabolic and Endocrine Energy (19-38)
    "ATP", "Insulin", "Glucagon", "Norepinephrine", "Aldosterone", "ADH_Vasopressin",
    "EPO", "Ghrelin", "Leptin", "Histamine", "Endorphins", "GrowthHormone",
    "DHEA", "Pregnenolone", "Prolactin", "Cytokines", "NitricOxide", "Melatonin",
    "Orexin", "Adenosine",
    # D. Electrolyte, Thyroid, and Pressure Regulation (39-48)
    "Sodium", "Potassium", "Calcium", "Magnesium", "TRH", "TSH", "T3", "T4",
    "Renin", "AngiotensinII"
]

class Somynence48Simulator:
    def __init__(self):
        # Initialize concentration array (1-indexed matching C1-C48, index 0 unused)
        self.C = cygemm.snumblits.zeros(49)
        self.setpoints = cygemm.snumblits.zeros(49)
        self.alpha = cygemm.snumblits.zeros(49)
        self.delta = cygemm.snumblits.zeros(49)
        
        # Set default values
        for i in range(1, 49):
            self.setpoints[i] = 1.0
            self.C[i] = 1.0
            
            # Restorative rates (alpha) and decay rates (delta) scaled by TAP classes
            if i in [8, 9, 22, 28]: # Fast stress systems (Adrenaline, Cortisol, Norepinephrine, Histamine)
                self.alpha[i] = PHI_INV2  # ~0.382
                self.delta[i] = PHI_INV4  # ~0.146 (fast recovery clearing)
            elif i in [1, 2, 3, 13, 14, 15]: # Slow structural systems (Protein, Fat, Carbohydrate, Serotonin, GABA, Oxytocin)
                self.alpha[i] = PHI_INV8  # ~0.021
                self.delta[i] = PHI_INV8  # ~0.021 (very persistent)
            else: # Moderate systems
                self.alpha[i] = PHI_INV4  # ~0.146
                self.delta[i] = PHI_INV6  # ~0.056
                
        # Setpoints adjustments for realistic baselines
        self.setpoints[4] = 70.0  # Water volume
        self.C[4] = 70.0
        self.setpoints[39] = 140.0 # Sodium baseline (mEq/L)
        self.C[39] = 140.0
        self.setpoints[40] = 4.5   # Potassium baseline (mEq/L)
        self.C[40] = 4.5
        self.setpoints[41] = 2.4   # Calcium baseline (mmol/L)
        self.C[41] = 2.4
        self.setpoints[42] = 1.0   # Magnesium baseline (mmol/L)
        self.C[42] = 1.0

    def step(self, dt, inputs):
        """Perform one Euler integration step."""
        # Unpack inputs
        threat = inputs.get("Threat", 0.0)
        reward = inputs.get("Reward", 0.0)
        novelty = inputs.get("Novelty", 0.0)
        activity_demand = inputs.get("ActivityDemand", 0.0)
        breath_drive = inputs.get("BreathDrive", 0.1)
        sleep_pressure = inputs.get("SleepPressure", 0.0)
        circadian_day = inputs.get("CircadianDay", 1.0)
        circadian_night = inputs.get("CircadianNight", 0.0)
        social_safety = inputs.get("SocialSafety", 1.0)
        inflammatory_load = inputs.get("InflammatoryLoad", 0.0)
        pain_load = inputs.get("PainLoad", 0.0)
        hydration_input = inputs.get("HydrationInput", 0.1)
        nutrition_input = inputs.get("NutritionInput", 0.1)
        protein_input = inputs.get("ProteinInput", 0.0)
        heat_load = inputs.get("HeatLoad", 0.0)
        sex_cue = inputs.get("SexCue", 0.0)
        
        # Read current state into readable variables
        c = self.C
        protein, fat, carbo, water, oxygen, co2 = c[1], c[2], c[3], c[4], c[5], c[6]
        dopamine, adrenaline, cortisol, testosterone, estrogen, progesterone = c[7], c[8], c[9], c[10], c[11], c[12]
        serotonin, gaba, oxytocin, acetylcholine, anandamide, glutamate = c[13], c[14], c[15], c[16], c[17], c[18]
        atp, insulin, glucagon, norepinephrine, aldosterone, adh = c[19], c[20], c[21], c[22], c[23], c[24]
        epo, ghrelin, leptin, histamine, endorphins, gh = c[25], c[26], c[27], c[28], c[29], c[30]
        dhea, pregnenolone, prolactin, cytokines, nitric_oxide, melatonin = c[31], c[32], c[33], c[34], c[35], c[36]
        orexin, adenosine = c[37], c[38]
        sodium, potassium, calcium, magnesium, trh, tsh, t3, t4 = c[39], c[40], c[41], c[42], c[43], c[44], c[45], c[46]
        renin, angiotensin = c[47], c[48]

        # Derived Cluster Variables (verbatim from specification)
        e_met = clamp(0.20*atp + 0.10*oxygen + 0.08*carbo + 0.08*fat + 0.06*t3 + 0.05*t4 + 0.05*magnesium + 0.04*water + 0.03*potassium - 0.10*cortisol - 0.08*cytokines - 0.08*adenosine)
        d_drv = clamp(0.22*dopamine + 0.12*acetylcholine + 0.10*orexin + 0.08*norepinephrine + 0.06*testosterone - 0.10*prolactin - 0.08*adenosine)
        g_inh = clamp(0.24*gaba + 0.10*progesterone + 0.08*magnesium + 0.08*anandamide + 0.06*breath_drive - 0.14*glutamate - 0.08*histamine - 0.06*threat)
        s_stab = clamp(0.26*serotonin + 0.08*oxytocin + 0.06*melatonin + 0.05*magnesium + 0.05*dhea - 0.12*cortisol - 0.08*cytokines - 0.06*norepinephrine)
        o_bond = clamp(0.30*oxytocin + 0.10*estrogen + 0.08*serotonin + 0.06*progesterone + 0.05*endorphins - 0.12*threat - 0.08*cortisol)
        c_str = clamp(0.26*cortisol + 0.14*norepinephrine + 0.10*adrenaline + 0.10*histamine + 0.10*cytokines + 0.06*angiotensin - 0.10*oxytocin - 0.08*gaba - 0.08*dhea - 0.08*breath_drive)
        a_arous = clamp(0.20*norepinephrine + 0.18*adrenaline + 0.12*orexin + 0.08*dopamine + 0.06*histamine - 0.12*gaba - 0.10*melatonin - 0.08*adenosine)
        b_body = clamp(0.18*breath_drive + 0.12*water/70.0 + 0.10*magnesium + 0.08*sodium/140.0 + 0.08*potassium/4.5 + 0.08*nitric_oxide + 0.08*oxygen + 0.06*calcium/2.4 + 0.06*melatonin - 0.12*cortisol - 0.10*cytokines - 0.08*pain_load)

        # Derived Functional Variables
        m_func = clamp(0.45*e_met + 0.20*b_body - 0.15*c_str + 0.10*t3 + 0.10*atp)
        v_func = clamp(0.35*b_body + 0.20*g_inh + 0.15*o_bond + 0.10*nitric_oxide - 0.20*a_arous - 0.10*c_str)
        h_func = clamp(0.20*testosterone + 0.15*estrogen + 0.15*progesterone + 0.10*dhea + 0.10*pregnenolone + 0.10*gh - 0.15*cortisol - 0.05*cytokines)
        n_func = clamp(0.30*g_inh + 0.20*s_stab + 0.15*acetylcholine + 0.10*magnesium - 0.10*a_arous)
        e_func = clamp(0.28*d_drv + 0.18*a_arous + 0.10*acetylcholine + 0.08*orexin + 0.08*atp - 0.15*c_str - 0.10*adenosine)
        c_func = clamp(0.28*s_stab + 0.18*o_bond + 0.14*g_inh + 0.10*serotonin + 0.08*breath_drive - 0.18*c_str - 0.12*threat)

        # Resource Pool R (precursors)
        dr_dt = +0.18*o_bond + 0.12*e_met + 0.10*b_body + 0.08*s_stab - 0.10*c_str - 0.08*a_arous - 0.08*pain_load
        
        # Grand Unified Master Equation (Action A)
        numerator = ((dopamine + testosterone) * acetylcholine) * oxytocin
        denominator = serotonin + (gaba * anandamide) - cortisol
        # Avoid division by zero and capture boundary collapse (A -> negative reaction)
        if denominator <= 0.02:
            action_a = glutamate * (numerator / 0.02) * -1.0 # Destructive reaction
        else:
            action_a = glutamate * (numerator / denominator)

        # 4-Axis Projections
        o_axis = +0.30*c_func + 0.20*h_func + 0.15*v_func + 0.10*o_bond - 0.20*c_str - 0.10*threat
        z_axis = +0.30*v_func + 0.25*m_func + 0.15*b_body + 0.10*breath_drive - 0.20*a_arous - 0.10*pain_load
        y_axis = +0.28*c_func + 0.18*n_func + 0.10*s_stab - 0.18*threat
        x_axis = +0.30*e_func + 0.20*d_drv + 0.10*a_arous + 0.10*acetylcholine - 0.15*c_str - 0.10*adenosine

        # Derived variables for equations
        metabolic_heat = atp * (t3 + t4)
        sleep_quality = melatonin * gh
        recovery_success = max(0.1, 1.0 - c_str)

        # Coupling terms (derivations of dC_i/dt)
        dc = cygemm.snumblits.zeros(49)
        
        # C1-C6 Substrate Layer
        dc[1] = self.alpha[1]*(self.setpoints[1] - protein) + 0.1*protein_input + 0.05*gh + 0.05*testosterone - 0.05*cortisol - 0.05*inflammatory_load - self.delta[1]*protein
        dc[2] = self.alpha[2]*(self.setpoints[2] - fat) + 0.1*nutrition_input + 0.05*insulin + 0.02*leptin - 0.05*glucagon - 0.05*norepinephrine - 0.05*activity_demand - self.delta[2]*fat
        dc[3] = self.alpha[3]*(self.setpoints[3] - carbo) + 0.1*nutrition_input + 0.05*glucagon - 0.05*insulin - 0.05*activity_demand - 0.02*orexin - self.delta[3]*carbo
        dc[4] = self.alpha[4]*(self.setpoints[4] - water) + 1.0*hydration_input + 0.5*adh + 0.5*aldosterone - 0.2*heat_load - 0.2*activity_demand - self.delta[4]*water
        dc[5] = self.alpha[5]*(self.setpoints[5] - oxygen) + 0.5*breath_drive + 0.1*epo + 0.1*nitric_oxide - 0.2*activity_demand - 0.1*co2 - self.delta[5]*oxygen
        dc[6] = self.alpha[6]*(self.setpoints[6] - co2) + 0.2*activity_demand + 0.1*metabolic_heat - 0.2*breath_drive - 0.1*oxygen - self.delta[6]*co2
        
        # C7-C18 Salience Layer
        dc[7] = self.alpha[7]*(self.setpoints[7] - dopamine) + 0.2*reward + 0.2*novelty + 0.1*acetylcholine + 0.1*norepinephrine - 0.1*cortisol - 0.05*prolactin - 0.1*adenosine + 0.05*recovery_success - self.delta[7]*dopamine
        dc[8] = self.alpha[8]*(self.setpoints[8] - adrenaline) + 0.3*threat + 0.1*pain_load + 0.1*heat_load + 0.1*norepinephrine - 0.1*gaba - 0.1*oxytocin - 0.1*breath_drive - self.delta[8]*adrenaline
        dc[9] = self.alpha[9]*(self.setpoints[9] - cortisol) + 0.3*threat + 0.1*inflammatory_load + 0.1*pain_load + 0.1*norepinephrine + 0.05*histamine - 0.1*gaba - 0.1*oxytocin - 0.05*dhea - 0.1*breath_drive - 0.05*b_body - self.delta[9]*cortisol
        dc[10] = self.alpha[10]*(self.setpoints[10] - testosterone) + 0.1*recovery_success + 0.05*protein + 0.1*sleep_quality + 0.1*sex_cue - 0.1*cortisol - 0.05*cytokines - self.delta[10]*testosterone
        dc[11] = self.alpha[11]*(self.setpoints[11] - estrogen) + 0.05*nutrition_input + 0.05*social_safety + 0.05*progesterone - 0.1*cortisol - 0.05*inflammatory_load - self.delta[11]*estrogen
        dc[12] = self.alpha[12]*(self.setpoints[12] - progesterone) + 0.1*pregnenolone + 0.05*social_safety + 0.05*melatonin - 0.1*cortisol - 0.05*inflammatory_load - self.delta[12]*progesterone
        dc[13] = self.alpha[13]*(self.setpoints[13] - serotonin) + 0.1*social_safety + 0.1*oxytocin + 0.1*circadian_day + 0.05*magnesium - 0.1*cortisol - 0.05*inflammatory_load - 0.05*adenosine + 0.05*recovery_success - self.delta[13]*serotonin
        dc[14] = self.alpha[14]*(self.setpoints[14] - gaba) + 0.05*magnesium + 0.05*progesterone + 0.1*breath_drive + 0.05*serotonin - 0.1*glutamate - 0.1*threat - 0.05*histamine + 0.05*b_body - self.delta[14]*gaba
        dc[15] = self.alpha[15]*(self.setpoints[15] - oxytocin) + 0.2*social_safety + 0.2*social_safety + 0.1*breath_drive + 0.05*estrogen - 0.1*threat - 0.1*cortisol - self.delta[15]*oxytocin
        dc[16] = self.alpha[16]*(self.setpoints[16] - acetylcholine) + 0.2*inputs.get("FocusedTraining", 0.0) + 0.1*inputs.get("MotorPrecisionDemand", 0.0) + 0.1*breath_drive - 0.05*sleep_pressure - 0.05*cortisol - self.delta[16]*acetylcholine
        dc[17] = self.alpha[17]*(self.setpoints[17] - anandamide) + 0.1*endorphins + 0.1*breath_drive + 0.1*oxytocin - 0.1*cortisol - 0.05*inflammatory_load - self.delta[17]*anandamide
        dc[18] = self.alpha[18]*(self.setpoints[18] - glutamate) + 0.2*inputs.get("FocusedTraining", 0.0) + 0.1*novelty + 0.1*threat + 0.1*acetylcholine - 0.1*gaba - 0.05*magnesium - 0.05*sleep_pressure - self.delta[18]*glutamate
        
        # C19-C38 Metabolic Layer
        dc[19] = self.alpha[19]*(self.setpoints[19] - atp) + 0.1*oxygen + 0.1*carbo + 0.1*fat + 0.05*t3 + 0.05*t4 + 0.05*magnesium - 0.2*activity_demand - 0.1*cortisol - 0.05*cytokines + 0.05*recovery_success - self.delta[19]*atp
        dc[20] = self.alpha[20]*(self.setpoints[20] - insulin) + 0.2*carbo + 0.05*leptin - 0.1*glucagon - 0.1*adrenaline - 0.1*cortisol - self.delta[20]*insulin
        dc[21] = self.alpha[21]*(self.setpoints[21] - glucagon) + 0.2*max(0.0, 1.0 - carbo) + 0.1*adrenaline + 0.1*cortisol - 0.1*insulin - self.delta[21]*glucagon
        dc[22] = self.alpha[22]*(self.setpoints[22] - norepinephrine) + 0.2*threat + 0.1*novelty + 0.1*orexin + 0.05*histamine - 0.1*gaba - 0.1*oxytocin - 0.1*breath_drive - self.delta[22]*norepinephrine
        dc[23] = self.alpha[23]*(self.setpoints[23] - aldosterone) + 0.1*angiotensin + 0.1*max(0.0, 140.0 - sodium) + 0.1*max(0.0, 70.0 - water) - 0.05*water - self.delta[23]*aldosterone
        dc[24] = self.alpha[24]*(self.setpoints[24] - adh) + 0.2*max(0.0, 70.0 - water) + 0.1*angiotensin + 0.1*threat - 0.1*water - self.delta[24]*adh
        dc[25] = self.alpha[25]*(self.setpoints[25] - epo) + 0.1*max(0.0, 1.0 - oxygen) + 0.1*activity_demand - 0.05*inflammatory_load - self.delta[25]*epo
        dc[26] = self.alpha[26]*(self.setpoints[26] - ghrelin) + 0.2*max(0.0, 1.0 - carbo) + 0.1*adenosine + 0.1*cortisol - 0.1*leptin - 0.1*insulin - self.delta[26]*ghrelin
        dc[27] = self.alpha[27]*(self.setpoints[27] - leptin) + 0.1*fat + 0.05*insulin - 0.05*adenosine - 0.05*cortisol - self.delta[27]*leptin
        dc[28] = self.alpha[28]*(self.setpoints[28] - histamine) + 0.2*inflammatory_load + 0.1*threat + 0.1*circadian_day - 0.1*gaba - 0.1*melatonin - self.delta[28]*histamine
        dc[29] = self.alpha[29]*(self.setpoints[29] - endorphins) + 0.2*activity_demand + 0.1*pain_load + 0.1*breath_drive - 0.1*cortisol - self.delta[29]*endorphins
        dc[30] = self.alpha[30]*(self.setpoints[30] - gh) + 0.2*sleep_quality + 0.1*recovery_success + 0.05*protein - 0.1*cortisol - 0.05*max(0.0, insulin - 1.0) - self.delta[30]*gh
        dc[31] = self.alpha[31]*(self.setpoints[31] - dhea) + 0.1*recovery_success + 0.05*sleep_quality + 0.05*testosterone - 0.1*cortisol - 0.1*threat - self.delta[31]*dhea
        dc[32] = self.alpha[32]*(self.setpoints[32] - pregnenolone) + 0.1*recovery_success + 0.05*fat - 0.1*threat - 0.1*cortisol - self.delta[32]*pregnenolone
        dc[33] = self.alpha[33]*(self.setpoints[33] - prolactin) + 0.1*melatonin + 0.1*cortisol - 0.1*dopamine - self.delta[33]*prolactin
        dc[34] = self.alpha[34]*(self.setpoints[34] - cytokines) + 0.2*inflammatory_load + 0.1*pain_load + 0.1*cortisol + 0.1*adenosine - 0.1*oxytocin - 0.05*dhea - 0.05*endorphins - self.delta[34]*cytokines
        dc[35] = self.alpha[35]*(self.setpoints[35] - nitric_oxide) + 0.1*breath_drive + 0.1*activity_demand + 0.1*oxytocin + 0.05*gaba - 0.1*cortisol - 0.05*inflammatory_load - self.delta[35]*nitric_oxide
        dc[36] = self.alpha[36]*(self.setpoints[36] - melatonin) + 0.3*circadian_night + 0.1*serotonin - 0.1*circadian_day - 0.05*histamine - 0.05*orexin - self.delta[36]*melatonin
        dc[37] = self.alpha[37]*(self.setpoints[37] - orexin) + 0.2*circadian_day + 0.1*novelty + 0.1*ghrelin + 0.1*norepinephrine - 0.1*melatonin - 0.1*adenosine - self.delta[37]*orexin
        dc[38] = self.alpha[38]*(self.setpoints[38] - adenosine) + 0.2*circadian_day + 0.1*activity_demand - 0.1*sleep_quality - self.delta[38]*adenosine
        
        # C39-C48 Electrolyte Layer
        dc[39] = self.alpha[39]*(self.setpoints[39] - sodium) + 0.5*hydration_input + 0.2*aldosterone - 0.1*activity_demand - 0.05*water - self.delta[39]*sodium
        dc[40] = self.alpha[40]*(self.setpoints[40] - potassium) + 0.1*nutrition_input + 0.05*atp - 0.05*insulin - 0.05*cortisol - self.delta[40]*potassium
        dc[41] = self.alpha[41]*(self.setpoints[41] - calcium) + 0.1*nutrition_input - 0.05*cortisol - 0.05*inflammatory_load - self.delta[41]*calcium
        dc[42] = self.alpha[42]*(self.setpoints[42] - magnesium) + 0.1*nutrition_input + 0.05*recovery_success - 0.05*cortisol - 0.05*activity_demand - self.delta[42]*magnesium
        dc[43] = self.alpha[43]*(self.setpoints[43] - trh) + 0.1*circadian_day + 0.1*max(0.0, 1.0 - atp) - 0.05*cortisol - 0.05*inflammatory_load - self.delta[43]*trh
        dc[44] = self.alpha[44]*(self.setpoints[44] - tsh) + 0.1*trh - 0.05*t3 - 0.05*t4 - 0.05*cortisol - self.delta[44]*tsh
        dc[45] = self.alpha[45]*(self.setpoints[45] - t3) + 0.1*tsh + 0.05*magnesium - 0.05*cortisol - 0.05*cytokines - self.delta[45]*t3
        dc[46] = self.alpha[46]*(self.setpoints[46] - t4) + 0.1*tsh - 0.05*t3 - 0.05*cortisol - 0.05*cytokines - self.delta[46]*t4
        dc[47] = self.alpha[47]*(self.setpoints[47] - renin) + 0.1*max(0.0, 70.0 - water) + 0.05*nitric_oxide + 0.05*norepinephrine - 0.05*water - 0.05*sodium/140.0 - self.delta[47]*renin
        dc[48] = self.alpha[48]*(self.setpoints[48] - angiotensin) + 0.1*renin + 0.1*max(0.0, 70.0 - water) + 0.05*norepinephrine - 0.05*nitric_oxide - 0.05*water - self.delta[48]*angiotensin

        # Euler Update
        for i in range(1, 49):
            self.C[i] += dc[i] * dt
            # Prevent negative concentrations
            if self.C[i] < 0.0:
                self.C[i] = 0.0
                
        return {
            "action_a": round(action_a, 4),
            "e_met": round(e_met, 4),
            "d_drv": round(d_drv, 4),
            "g_inh": round(g_inh, 4),
            "s_stab": round(s_stab, 4),
            "o_bond": round(o_bond, 4),
            "c_str": round(c_str, 4),
            "a_arous": round(a_arous, 4),
            "b_body": round(b_body, 4),
            "o_axis": round(o_axis, 4),
            "z_axis": round(z_axis, 4),
            "y_axis": round(y_axis, 4),
            "x_axis": round(x_axis, 4),
            "R": round(dr_dt * dt, 4)
        }

def clamp(val, min_val=0.0, max_val=1.0):
    return max(min_val, min(max_val, val))

def run_simulation():
    # Setup simulator
    sim = Somynence48Simulator()
    dt = 0.1 # 100ms time step
    steps = 100 # 10 seconds simulation per phase
    
    scenarios = {
        "Threat/Combat (The Vicious Cycle)": {
            "Threat": 1.5, "PainLoad": 0.8, "SocialSafety": 0.0, "BreathDrive": 0.05,
            "ActivityDemand": 0.9, "FocusedTraining": 0.0
        },
        "Active Recovery/Ritual (The Reset)": {
            "Threat": 0.0, "PainLoad": 0.1, "SocialSafety": 1.2, "BreathDrive": 1.0, # Leveling hips, deep breath
            "ActivityDemand": 0.1, "FocusedTraining": 0.5
        },
        "Proactive Tensegrity (The Harmonious Loop)": {
            "Threat": 0.0, "PainLoad": 0.0, "SocialSafety": 1.5, "BreathDrive": 1.5, # Distant mountain vision
            "ActivityDemand": 0.5, "FocusedTraining": 1.5
        }
    }
    
    results = {}
    
    for name, inputs in scenarios.items():
        print(f"\n  [*] Running Scenario: {name}")
        state_history = []
        
        # Reset simulator state slightly for each scenario to baseline
        sim.C[9] = 1.0  # Reset Cortisol
        sim.C[13] = 1.0 # Reset Serotonin
        sim.C[14] = 1.0 # Reset GABA
        sim.C[15] = 1.0 # Reset Oxytocin
        sim.C[7] = 1.0  # Reset Dopamine
        
        for s in range(steps):
            metrics = sim.step(dt, inputs)
            state_history.append({
                "step": s,
                "cortisol": round(sim.C[9], 4),
                "serotonin": round(sim.C[13], 4),
                "gaba": round(sim.C[14], 4),
                "oxytocin": round(sim.C[15], 4),
                "dopamine": round(sim.C[7], 4),
                "atp": round(sim.C[19], 4),
                "action_a": metrics["action_a"],
                "c_str": metrics["c_str"],
                "s_stab": metrics["s_stab"],
                "b_body": metrics["b_body"],
                "x_axis": metrics["x_axis"],
                "y_axis": metrics["y_axis"],
                "z_axis": metrics["z_axis"],
                "o_axis": metrics["o_axis"]
            })
            
        results[name] = state_history
        final = state_history[-1]
        print(f"      Final Cortisol  : {final['cortisol']}")
        print(f"      Final Serotonin : {final['serotonin']}")
        print(f"      Final Action A  : {final['action_a']}")
        print(f"      Final Z-Axis    : {final['z_axis']}")
        
    return results

def main():
    print("=" * 80)
    print("  TAP UPGRADED BIOCHEMISTRY: SOMYNENCE 48-CHEMISTRY ODE SIMULATION")
    print("=" * 80)
    
    results = run_simulation()
    
    # Export results
    out_dir = os.path.dirname(os.path.abspath(__file__))
    out_path = os.path.join(out_dir, "../assets/tap_somynence_48_sim_results.json")
    
    # Ensure assets directory exists
    os.makedirs(os.path.dirname(out_path), exist_ok=True)
    
    with open(out_path, "w") as f:
        json.dump(results, f, indent=2)
        
    print(f"\n  [EXPORT] 48-Chemistry simulation results saved -> {out_path}")
    print("=" * 80)

if __name__ == "__main__":
    main()

# ==============================================================================
# TAP COHERENCE BRAID (100% Coherence Standard)
#   - Constants: PHI, PHI_INV4, PHI_INV13, phi
#   - Breath Clock: N_B = 8, gamma_breath = 1.013, psi_breath = 0.0265
#   - Temporal Anchor: SOLSTICE_2026 (8.12133d base period)
#   - Cosmic Bodies: Earth, Sun, Moon, Mars, Jupiter, Saturn, Mercury, Venus
# ==============================================================================
