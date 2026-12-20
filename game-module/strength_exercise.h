#pragma once
#include <stdint.h>
/* Exact Workout scenario identifiers from the public 1.0.2.1 listing. */
static int strength_exercise_scenario(uint32_t hash) {
    switch (hash) {
    case 0x3C488CD6u: // kneel_pushups_ground
    case 0xB16F0A09u: // lean_railing_stretch
    case 0x79245B1Cu: // lying_plank
    case 0x30CF8238u: // lying_ground_situps
    case 0x3E3AA593u: // lying_ground_hipthrusts
    case 0xCA0D442Au: // lying_ground_bicyclecrunches
    case 0xEC7A3741u: // hash_EC7A3741
    case 0x81BDCA66u: // buddy_prop_benchpress_lift
    case 0x6CD56DAAu: // buddy_prop_squatrack_squats
    case 0x6327F410u: // buddy_prop_exercisebike
    case 0x77702E02u: // buddy_prop_treadmill
    case 0x6E9FDFF8u: // buddy_prop_pullupbar_pullup
    case 0x77B9218Du: // prop_treadmill
    case 0x5536868Du: // prop_benchpress_lift
    case 0x924F0761u: // prop_pullupbar_pullup_205cm
    case 0x8EC5546Eu: // prop_pullupbar_pullup_240cm
    case 0x39A613ECu: // prop_workoutbench_flat_dumbbellfly
    case 0xF3D744ADu: // prop_dipbar_dips
    case 0x895F59EFu: // prop_workoutbench_flat_dumbbellpress
    case 0xAAD69EFEu: // prop_squatrack_squats
    case 0x50185161u: // prop_latpulldown
    case 0x5D9AAF26u: // prop_legpress
    case 0xEE1E4403u: // prop_pectoralfly
    case 0x16B31DDDu: // prop_cablecrossovers
    case 0xE8E1BA72u: // prop_exercisebike
    case 0xCE5D1B62u: // sit_bench_curls_rightarm
    case 0xAE721438u: // sit_bench_curls_leftarm
    case 0x72CD03E6u: // stand_squats
    case 0x1C1FF1BAu: // stand_curls_botharmsalternating
    case 0x65591ABBu: // stand_stretch
    case 0x281E9F1Eu: // stand_burpee
    case 0xF468EA13u: // stand_barbell_bicepcurls
    case 0x66013227u: // stand_dumbbell_frontraises
    case 0xF923C1BBu: // stand_barbell_deadlift
    case 0x71B2E70Eu: // stand_lateralraises
    case 0x21DB11A2u: // stand_dumbbell_shrug
    case 0xD9FB3C93u: // stand_stretch_arms
        return 1;
    default: return 0;
    }
}
