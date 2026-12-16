#pragma once
#include <cmath>

// Cuantiza una transposición (en semitonos) a una escala.
// Asume que el material de entrada está en la tónica elegida.
struct Quantizer
{
    static constexpr int numScales = 8;

    static int mask (int scale)
    {
        // bit n = semitono n sobre la tónica
        static constexpr int m[numScales] = {
            0xFFF,  // Chromatic
            0xAB5,  // Major       0 2 4 5 7 9 11
            0x5AD,  // Minor       0 2 3 5 7 8 10
            0x6AD,  // Dorian      0 2 3 5 7 9 10
            0x5AB,  // Phrygian    0 1 3 5 7 8 10
            0x9AD,  // Harm. minor 0 2 3 5 7 8 11
            0x295,  // Maj pent    0 2 4 7 9
            0x4A9 };// Min pent    0 3 5 7 10
        return m[scale < 0 || scale >= numScales ? 0 : scale];
    }

    static float quantize (float semis, int scale, int root)
    {
        const int m = mask (scale);
        const int centre = (int) std::lround (semis);
        float best = (float) centre, bestDist = 100.0f;

        for (int n = centre - 6; n <= centre + 6; ++n)
        {
            const int degree = ((n - root) % 12 + 12) % 12;
            const float dist = std::abs ((float) n - semis);
            if (((m >> degree) & 1) != 0 && dist < bestDist)
            {
                best = (float) n;
                bestDist = dist;
            }
        }
        return best;
    }
};
