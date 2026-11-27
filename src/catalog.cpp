#include "catalog.h"

#include <cstring>

namespace Catalog {

const QVector<Star> &stars() {
    static const QVector<Star> list = {
        // Ursa Minor
        {"aUMi", 2.530, 89.264, 1.98, "Polaris"}, {"bUMi", 14.845, 74.156, 2.08, "Kochab"},
        {"gUMi", 15.345, 71.834, 3.05, ""}, {"dUMi", 17.537, 86.586, 4.35, ""},
        {"eUMi", 16.766, 82.037, 4.21, ""}, {"zUMi", 15.734, 77.794, 4.29, ""},
        {"hUMi", 16.292, 75.755, 4.95, ""},
        // Ursa Major
        {"aUMa", 11.062, 61.751, 1.79, "Dubhe"}, {"bUMa", 11.031, 56.382, 2.37, "Merak"},
        {"gUMa", 11.897, 53.695, 2.44, ""}, {"dUMa", 12.257, 57.033, 3.31, ""},
        {"eUMa", 12.900, 55.960, 1.77, "Alioth"}, {"zUMa", 13.399, 54.925, 2.27, "Mizar"},
        {"hUMa", 13.792, 49.313, 1.86, "Alkaid"},
        // Cassiopeia
        {"bCas", 0.153, 59.150, 2.27, ""}, {"aCas", 0.675, 56.537, 2.24, "Schedar"},
        {"gCas", 0.945, 60.717, 2.47, ""}, {"dCas", 1.430, 60.235, 2.68, ""},
        {"eCas", 1.907, 63.670, 3.37, ""},
        // Cepheus
        {"aCep", 21.310, 62.585, 2.45, "Alderamin"}, {"bCep", 21.478, 70.561, 3.23, ""},
        {"gCep", 23.656, 77.632, 3.21, ""}, {"iCep", 22.828, 66.200, 3.52, ""},
        {"zCep", 22.181, 58.201, 3.35, ""},
        // Draco
        {"gDra", 17.943, 51.489, 2.23, "Eltanin"}, {"bDra", 17.507, 52.301, 2.79, ""},
        {"xDra", 17.892, 56.873, 3.75, ""}, {"dDra", 19.209, 67.661, 3.07, ""},
        {"eDra", 19.803, 70.268, 3.83, ""}, {"zDra", 17.146, 65.715, 3.17, ""},
        {"hDra", 16.400, 61.514, 2.73, ""}, {"tDra", 16.031, 58.565, 4.01, ""},
        {"iDra", 15.415, 58.966, 3.29, ""}, {"aDra", 14.073, 64.376, 3.65, "Thuban"},
        {"kDra", 12.558, 69.788, 3.87, ""}, {"lDra", 11.523, 69.331, 3.84, ""},
        // Cygnus
        {"aCyg", 20.690, 45.280, 1.25, "Deneb"}, {"gCyg", 20.370, 40.257, 2.23, ""},
        {"bCyg", 19.512, 27.960, 3.08, "Albireo"}, {"eCyg", 20.770, 33.970, 2.48, ""},
        {"dCyg", 19.750, 45.131, 2.87, ""}, {"zCyg", 21.216, 30.227, 3.21, ""},
        {"hCyg", 19.938, 35.083, 3.89, ""},
        // Lyra
        {"aLyr", 18.616, 38.784, 0.03, "Vega"}, {"zLyr", 18.746, 37.605, 4.30, ""},
        {"bLyr", 18.835, 33.363, 3.52, ""}, {"gLyr", 18.982, 32.690, 3.24, ""},
        {"dLyr", 18.908, 36.899, 4.30, ""},
        // Aquila
        {"aAql", 19.846, 8.868, 0.77, "Altair"}, {"gAql", 19.771, 10.613, 2.72, ""},
        {"bAql", 19.922, 6.407, 3.71, ""}, {"zAql", 19.090, 13.863, 2.99, ""},
        {"dAql", 19.425, 3.115, 3.36, ""}, {"tAql", 20.188, -0.821, 3.23, ""},
        {"lAql", 19.104, -4.882, 3.43, ""},
        // Hercules
        {"zHer", 16.688, 31.603, 2.81, ""}, {"hHer", 16.715, 38.922, 3.50, ""},
        {"pHer", 17.251, 36.809, 3.16, ""}, {"eHer", 17.005, 30.926, 3.92, ""},
        {"bHer", 16.504, 21.490, 2.78, ""},
        // Boötes and Corona Borealis
        {"aBoo", 14.261, 19.182, -0.05, "Arcturus"}, {"eBoo", 14.750, 27.074, 2.37, ""},
        {"hBoo", 13.911, 18.398, 2.68, ""}, {"gBoo", 14.535, 38.308, 3.03, ""},
        {"dBoo", 15.258, 33.315, 3.47, ""}, {"bBoo", 15.032, 40.390, 3.50, ""},
        {"rBoo", 14.531, 30.371, 3.58, ""}, {"aCrB", 15.578, 26.715, 2.23, ""},
        // Perseus
        {"aPer", 3.405, 49.861, 1.79, "Mirfak"}, {"bPer", 3.136, 40.956, 2.12, "Algol"},
        {"gPer", 3.080, 53.506, 2.91, ""}, {"dPer", 3.715, 47.788, 3.01, ""},
        {"ePer", 3.964, 40.010, 2.89, ""}, {"zPer", 3.902, 31.884, 2.85, ""},
        {"hPer", 2.845, 55.896, 3.76, ""}, {"kPer", 3.158, 44.857, 3.80, ""},
        {"rPer", 3.086, 38.840, 3.40, ""},
        // Auriga
        {"aAur", 5.278, 45.998, 0.08, "Capella"}, {"bAur", 5.992, 44.948, 1.90, ""},
        {"tAur", 5.995, 37.213, 2.62, ""}, {"iAur", 4.950, 33.166, 2.69, ""},
        // Taurus
        {"aTau", 4.599, 16.509, 0.85, "Aldebaran"}, {"bTau", 5.438, 28.608, 1.65, ""},
        {"zTau", 5.627, 21.143, 3.00, ""}, {"tTau", 4.478, 15.871, 3.40, ""},
        {"gTau", 4.330, 15.628, 3.65, ""}, {"dTau", 4.382, 17.543, 3.76, ""},
        {"eTau", 4.477, 19.180, 3.53, ""}, {"lTau", 4.011, 12.490, 3.40, ""},
        {"hTau", 3.791, 24.105, 2.87, ""},
        // Orion
        {"aOri", 5.919, 7.407, 0.50, "Betelgeuse"}, {"bOri", 5.242, -8.202, 0.13, "Rigel"},
        {"gOri", 5.419, 6.350, 1.64, "Bellatrix"}, {"dOri", 5.533, -0.299, 2.23, ""},
        {"eOri", 5.604, -1.202, 1.69, ""}, {"zOri", 5.679, -1.943, 1.77, ""},
        {"kOri", 5.796, -9.670, 2.06, ""}, {"lOri", 5.585, 9.934, 3.39, ""},
        // Gemini, Canis Minor, Canis Major
        {"aGem", 7.577, 31.888, 1.58, "Castor"}, {"bGem", 7.755, 28.026, 1.14, "Pollux"},
        {"gGem", 6.629, 16.399, 1.93, ""}, {"mGem", 6.383, 22.514, 2.88, ""},
        {"eGem", 6.732, 25.131, 2.98, ""}, {"dGem", 7.335, 21.982, 3.53, ""},
        {"aCMi", 7.655, 5.225, 0.34, "Procyon"}, {"bCMi", 7.453, 8.289, 2.89, ""},
        {"aCMa", 6.752, -16.716, -1.46, "Sirius"}, {"eCMa", 6.977, -28.972, 1.50, ""},
        {"dCMa", 7.140, -26.393, 1.83, ""}, {"bCMa", 6.378, -17.956, 1.98, ""},
        {"hCMa", 7.402, -29.303, 2.45, ""},
        // Leo
        {"aLeo", 10.140, 11.967, 1.35, "Regulus"}, {"bLeo", 11.818, 14.572, 2.14, "Denebola"},
        {"gLeo", 10.333, 19.842, 2.00, ""}, {"dLeo", 11.235, 20.524, 2.56, ""},
        {"tLeo", 11.237, 15.430, 3.33, ""}, {"hLeo", 10.122, 16.763, 3.50, ""},
        {"eLeo", 9.764, 23.774, 2.98, ""}, {"mLeo", 9.880, 26.007, 3.88, ""},
        {"zLeo", 10.278, 23.417, 3.44, ""},
        // Pegasus, Andromeda, Aries
        {"aPeg", 23.079, 15.205, 2.49, ""}, {"bPeg", 23.063, 28.083, 2.42, ""},
        {"gPeg", 0.220, 15.184, 2.83, ""}, {"aAnd", 0.140, 29.091, 2.06, "Alpheratz"},
        {"ePeg", 21.736, 9.875, 2.38, "Enif"}, {"zPeg", 22.691, 10.831, 3.40, ""},
        {"tPeg", 22.170, 6.198, 3.50, ""}, {"dAnd", 0.655, 30.861, 3.27, ""},
        {"bAnd", 1.162, 35.621, 2.05, "Mirach"}, {"gAnd", 2.065, 42.330, 2.10, ""},
        {"aAri", 2.120, 23.462, 2.00, "Hamal"}, {"bAri", 1.911, 20.808, 2.64, ""},
        {"gAri", 1.892, 19.294, 3.90, ""},
        // Scorpius
        {"aSco", 16.490, -26.432, 1.06, "Antares"}, {"dSco", 16.006, -22.622, 2.29, ""},
        {"bSco", 16.091, -19.806, 2.62, ""}, {"pSco", 15.981, -26.114, 2.89, ""},
        {"sSco", 16.353, -25.593, 2.89, ""}, {"tSco", 16.598, -28.216, 2.82, ""},
        {"eSco", 16.836, -34.293, 2.29, ""}, {"mSco", 16.864, -38.047, 3.00, ""},
        {"zSco", 16.910, -42.362, 3.60, ""}, {"hSco", 17.203, -43.239, 3.30, ""},
        {"qSco", 17.622, -42.998, 1.86, ""}, {"iSco", 17.793, -40.127, 3.00, ""},
        {"kSco", 17.708, -39.030, 2.40, ""}, {"lSco", 17.560, -37.104, 1.62, "Shaula"},
        // Sagittarius
        {"eSgr", 18.403, -34.385, 1.85, ""}, {"dSgr", 18.350, -29.828, 2.70, ""},
        {"lSgr", 18.466, -25.422, 2.81, ""}, {"sSgr", 18.921, -26.297, 2.05, "Nunki"},
        {"fSgr", 18.761, -26.991, 3.17, ""}, {"tSgr", 19.116, -27.671, 3.30, ""},
        {"zSgr", 19.044, -29.880, 2.60, ""}, {"gSgr", 18.097, -30.424, 2.99, ""},
        // Lone bright stars and the southern sky
        {"aVir", 13.420, -11.161, 0.97, "Spica"}, {"aPsA", 22.961, -29.622, 1.16, "Fomalhaut"},
        {"aCru", 12.443, -63.099, 0.77, "Acrux"}, {"bCru", 12.795, -59.689, 1.25, ""},
        {"gCru", 12.519, -57.113, 1.63, ""}, {"dCru", 12.252, -58.749, 2.80, ""},
        {"aCen", 14.660, -60.835, -0.27, "Rigil Kent"}, {"bCen", 14.064, -60.373, 0.61, "Hadar"},
        {"aCar", 6.399, -52.696, -0.74, "Canopus"}, {"aEri", 1.629, -57.237, 0.46, "Achernar"},
        {"sOct", 21.147, -88.956, 5.45, ""},
    };
    return list;
}

const QVector<Constellation> &constellations() {
    static const QVector<Constellation> list = {
        {"Ursa Minor", {{"aUMi", "dUMi"}, {"dUMi", "eUMi"}, {"eUMi", "zUMi"}, {"zUMi", "bUMi"},
                        {"bUMi", "gUMi"}, {"gUMi", "hUMi"}, {"hUMi", "zUMi"}}},
        {"Ursa Major", {{"aUMa", "bUMa"}, {"bUMa", "gUMa"}, {"gUMa", "dUMa"}, {"dUMa", "aUMa"},
                        {"dUMa", "eUMa"}, {"eUMa", "zUMa"}, {"zUMa", "hUMa"}}},
        {"Cassiopeia", {{"bCas", "aCas"}, {"aCas", "gCas"}, {"gCas", "dCas"}, {"dCas", "eCas"}}},
        {"Cepheus", {{"aCep", "bCep"}, {"bCep", "gCep"}, {"gCep", "iCep"}, {"iCep", "zCep"}, {"zCep", "aCep"}}},
        {"Draco", {{"bDra", "gDra"}, {"gDra", "xDra"}, {"xDra", "bDra"}, {"xDra", "dDra"}, {"dDra", "eDra"},
                   {"dDra", "zDra"}, {"zDra", "hDra"}, {"hDra", "tDra"}, {"tDra", "iDra"}, {"iDra", "aDra"},
                   {"aDra", "kDra"}, {"kDra", "lDra"}}},
        {"Cygnus", {{"aCyg", "gCyg"}, {"gCyg", "hCyg"}, {"hCyg", "bCyg"}, {"dCyg", "gCyg"}, {"gCyg", "eCyg"},
                    {"eCyg", "zCyg"}}},
        {"Lyra", {{"aLyr", "zLyr"}, {"zLyr", "bLyr"}, {"bLyr", "gLyr"}, {"gLyr", "dLyr"}, {"dLyr", "zLyr"}}},
        {"Aquila", {{"zAql", "gAql"}, {"gAql", "aAql"}, {"aAql", "bAql"}, {"bAql", "tAql"}, {"aAql", "dAql"},
                    {"dAql", "lAql"}}},
        {"Hercules", {{"zHer", "hHer"}, {"hHer", "pHer"}, {"pHer", "eHer"}, {"eHer", "zHer"}, {"zHer", "bHer"}}},
        {"Boötes", {{"aBoo", "eBoo"}, {"eBoo", "dBoo"}, {"dBoo", "bBoo"}, {"bBoo", "gBoo"}, {"gBoo", "rBoo"},
                    {"rBoo", "aBoo"}, {"aBoo", "hBoo"}}},
        {"Perseus", {{"hPer", "gPer"}, {"gPer", "aPer"}, {"aPer", "dPer"}, {"dPer", "ePer"}, {"ePer", "zPer"},
                     {"aPer", "kPer"}, {"kPer", "bPer"}, {"bPer", "rPer"}}},
        {"Auriga", {{"aAur", "bAur"}, {"bAur", "tAur"}, {"tAur", "bTau"}, {"bTau", "iAur"}, {"iAur", "aAur"}}},
        {"Taurus", {{"gTau", "dTau"}, {"dTau", "eTau"}, {"eTau", "bTau"}, {"gTau", "tTau"}, {"tTau", "aTau"},
                    {"aTau", "zTau"}, {"gTau", "lTau"}}},
        {"Orion", {{"lOri", "aOri"}, {"lOri", "gOri"}, {"aOri", "zOri"}, {"gOri", "dOri"}, {"dOri", "eOri"},
                   {"eOri", "zOri"}, {"zOri", "kOri"}, {"dOri", "bOri"}}},
        {"Gemini", {{"aGem", "eGem"}, {"eGem", "mGem"}, {"bGem", "dGem"}, {"dGem", "gGem"}, {"aGem", "bGem"}}},
        {"Canis Minor", {{"aCMi", "bCMi"}}},
        {"Canis Major", {{"bCMa", "aCMa"}, {"aCMa", "dCMa"}, {"dCMa", "eCMa"}, {"dCMa", "hCMa"}}},
        {"Leo", {{"aLeo", "hLeo"}, {"hLeo", "gLeo"}, {"gLeo", "zLeo"}, {"zLeo", "mLeo"}, {"mLeo", "eLeo"},
                 {"gLeo", "dLeo"}, {"dLeo", "bLeo"}, {"bLeo", "tLeo"}, {"tLeo", "aLeo"}, {"dLeo", "tLeo"}}},
        {"Pegasus", {{"aPeg", "bPeg"}, {"bPeg", "aAnd"}, {"aAnd", "gPeg"}, {"gPeg", "aPeg"}, {"aPeg", "zPeg"},
                     {"zPeg", "tPeg"}, {"tPeg", "ePeg"}}},
        {"Andromeda", {{"aAnd", "dAnd"}, {"dAnd", "bAnd"}, {"bAnd", "gAnd"}}},
        {"Aries", {{"aAri", "bAri"}, {"bAri", "gAri"}}},
        {"Scorpius", {{"bSco", "dSco"}, {"dSco", "pSco"}, {"dSco", "sSco"}, {"sSco", "aSco"}, {"aSco", "tSco"},
                      {"tSco", "eSco"}, {"eSco", "mSco"}, {"mSco", "zSco"}, {"zSco", "hSco"}, {"hSco", "qSco"},
                      {"qSco", "iSco"}, {"iSco", "kSco"}, {"kSco", "lSco"}}},
        {"Sagittarius", {{"gSgr", "dSgr"}, {"dSgr", "eSgr"}, {"eSgr", "gSgr"}, {"dSgr", "lSgr"}, {"lSgr", "fSgr"},
                         {"fSgr", "dSgr"}, {"fSgr", "sSgr"}, {"sSgr", "tSgr"}, {"tSgr", "zSgr"}, {"zSgr", "fSgr"},
                         {"zSgr", "eSgr"}}},
        {"Crux", {{"aCru", "gCru"}, {"bCru", "dCru"}}},
    };
    return list;
}

const QVector<DeepSky> &deepSky() {
    using K = Kind;
    static const QVector<DeepSky> list = {
        {"M1", "Crab Nebula", K::SupernovaRemnant, 5.575, 22.015, 8.4, 6},
        {"M2", "", K::GlobularCluster, 21.558, -0.823, 6.5, 16},
        {"M3", "", K::GlobularCluster, 13.703, 28.377, 6.2, 18},
        {"M4", "", K::GlobularCluster, 16.393, -26.526, 5.6, 36},
        {"M5", "", K::GlobularCluster, 15.310, 2.081, 5.6, 23},
        {"M7", "Ptolemy Cluster", K::OpenCluster, 17.898, -34.79, 3.3, 80},
        {"M8", "Lagoon Nebula", K::EmissionNebula, 18.063, -24.383, 6.0, 90},
        {"M11", "Wild Duck Cluster", K::OpenCluster, 18.851, -6.267, 6.3, 14},
        {"M13", "Hercules Cluster", K::GlobularCluster, 16.695, 36.460, 5.8, 20},
        {"M15", "", K::GlobularCluster, 21.500, 12.167, 6.2, 18},
        {"M16", "Eagle Nebula", K::EmissionNebula, 18.313, -13.783, 6.0, 35},
        {"M17", "Omega Nebula", K::EmissionNebula, 18.346, -16.183, 6.0, 46},
        {"M20", "Trifid Nebula", K::EmissionNebula, 18.045, -23.033, 6.3, 28},
        {"M22", "", K::GlobularCluster, 18.607, -23.905, 5.1, 32},
        {"M27", "Dumbbell Nebula", K::PlanetaryNebula, 19.993, 22.721, 7.5, 8},
        {"M31", "Andromeda Galaxy", K::Galaxy, 0.712, 41.269, 3.4, 190},
        {"M33", "Triangulum Galaxy", K::Galaxy, 1.564, 30.660, 5.7, 70},
        {"M35", "", K::OpenCluster, 6.149, 24.333, 5.3, 28},
        {"M37", "", K::OpenCluster, 5.873, 32.550, 6.2, 24},
        {"M42", "Orion Nebula", K::EmissionNebula, 5.588, -5.391, 4.0, 85},
        {"M44", "Beehive Cluster", K::OpenCluster, 8.667, 19.983, 3.7, 95},
        {"M45", "Pleiades", K::ReflectionNebula, 3.790, 24.117, 1.6, 110},
        {"M51", "Whirlpool Galaxy", K::Galaxy, 13.498, 47.195, 8.4, 11},
        {"M57", "Ring Nebula", K::PlanetaryNebula, 18.893, 33.029, 8.8, 1.4},
        {"M63", "Sunflower Galaxy", K::Galaxy, 13.264, 42.029, 8.6, 12},
        {"M64", "Black Eye Galaxy", K::Galaxy, 12.945, 21.683, 8.5, 10},
        {"M66", "Leo Triplet", K::Galaxy, 11.337, 12.991, 8.9, 9},
        {"M78", "", K::ReflectionNebula, 5.778, 0.050, 8.3, 8},
        {"M81", "Bode's Galaxy", K::Galaxy, 9.926, 69.065, 6.9, 27},
        {"M82", "Cigar Galaxy", K::Galaxy, 9.932, 69.680, 8.4, 11},
        {"M92", "", K::GlobularCluster, 17.285, 43.136, 6.4, 14},
        {"M97", "Owl Nebula", K::PlanetaryNebula, 11.248, 55.019, 9.9, 3.4},
        {"M101", "Pinwheel Galaxy", K::Galaxy, 14.053, 54.349, 7.9, 29},
        {"M104", "Sombrero Galaxy", K::Galaxy, 12.666, -11.623, 8.0, 9},
        {"M106", "", K::Galaxy, 12.316, 47.304, 8.4, 19},
        {"NGC 7000", "North America Nebula", K::EmissionNebula, 20.980, 44.330, 4.0, 120},
        {"IC 5070", "Pelican Nebula", K::EmissionNebula, 20.840, 44.350, 8.0, 60},
        {"NGC 6960", "Veil Nebula", K::SupernovaRemnant, 20.850, 30.700, 7.0, 180},
        {"NGC 6888", "Crescent Nebula", K::EmissionNebula, 20.202, 38.350, 7.4, 18},
        {"NGC 869", "Double Cluster", K::OpenCluster, 2.333, 57.133, 4.3, 60},
        {"IC 1805", "Heart Nebula", K::EmissionNebula, 2.555, 61.450, 6.5, 60},
        {"IC 1848", "Soul Nebula", K::EmissionNebula, 2.850, 60.430, 6.5, 60},
        {"NGC 281", "Pacman Nebula", K::EmissionNebula, 0.881, 56.617, 7.4, 35},
        {"NGC 7635", "Bubble Nebula", K::EmissionNebula, 23.344, 61.200, 10.0, 15},
        {"IC 1396", "Elephant's Trunk", K::EmissionNebula, 21.650, 57.500, 3.5, 170},
        {"NGC 7023", "Iris Nebula", K::ReflectionNebula, 21.027, 68.170, 7.1, 18},
        {"NGC 2237", "Rosette Nebula", K::EmissionNebula, 6.533, 4.950, 6.0, 80},
        {"IC 434", "Horsehead & Flame", K::EmissionNebula, 5.683, -2.458, 7.3, 60},
        {"NGC 1499", "California Nebula", K::EmissionNebula, 4.050, 36.420, 5.0, 145},
        {"IC 405", "Flaming Star Nebula", K::EmissionNebula, 5.270, 34.270, 6.0, 37},
        {"NGC 2174", "Monkey Head Nebula", K::EmissionNebula, 6.160, 20.500, 6.8, 40},
        {"NGC 2264", "Cone & Christmas Tree", K::EmissionNebula, 6.683, 9.900, 3.9, 40},
        {"NGC 253", "Sculptor Galaxy", K::Galaxy, 0.793, -25.288, 7.1, 27},
        {"NGC 891", "", K::Galaxy, 2.376, 42.349, 9.9, 13},
        {"NGC 4565", "Needle Galaxy", K::Galaxy, 12.606, 25.988, 9.6, 16},
        {"NGC 2392", "Eskimo Nebula", K::PlanetaryNebula, 7.486, 20.911, 9.1, 0.8},
        {"NGC 7293", "Helix Nebula", K::PlanetaryNebula, 22.494, -20.837, 7.6, 25},
        {"NGC 6543", "Cat's Eye Nebula", K::PlanetaryNebula, 17.977, 66.633, 8.1, 0.4},
        {"NGC 5139", "Omega Centauri", K::GlobularCluster, 13.447, -47.479, 3.9, 55},
        {"NGC 104", "47 Tucanae", K::GlobularCluster, 0.401, -72.081, 4.1, 50},
        {"LMC", "Large Magellanic Cloud", K::Galaxy, 5.392, -69.756, 0.9, 650},
        {"SMC", "Small Magellanic Cloud", K::Galaxy, 0.877, -72.800, 2.7, 320},
        {"NGC 3372", "Carina Nebula", K::EmissionNebula, 10.752, -59.867, 1.0, 120},
    };
    return list;
}

const Star *findStar(const char *id) {
    for (const auto &s : stars())
        if (std::strcmp(s.id, id) == 0)
            return &s;
    return nullptr;
}

QString kindKey(Kind kind) {
    switch (kind) {
    case Kind::EmissionNebula: return "emission";
    case Kind::ReflectionNebula: return "reflection";
    case Kind::PlanetaryNebula: return "planetary";
    case Kind::SupernovaRemnant: return "remnant";
    case Kind::Galaxy: return "galaxy";
    case Kind::GlobularCluster: return "globular";
    case Kind::OpenCluster: return "open";
    }
    return {};
}

double kindWeight(Kind kind) {
    switch (kind) {
    case Kind::EmissionNebula: return 1.0;
    case Kind::SupernovaRemnant: return 0.95;
    case Kind::Galaxy: return 0.9;
    case Kind::ReflectionNebula: return 0.85;
    case Kind::PlanetaryNebula: return 0.8;
    case Kind::GlobularCluster: return 0.7;
    case Kind::OpenCluster: return 0.5;
    }
    return 0.5;
}

bool moonSensitive(Kind kind) {
    return kind != Kind::OpenCluster && kind != Kind::GlobularCluster;
}

} // namespace Catalog
