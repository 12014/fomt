#include "rgb5_blend_weights.h"
#include <string.h>

extern "C" void BlendRgb5PaletteBank(u16 * destination, u16 const * first, u16 const * second,
    Rgb5BlendWeights weights) NAKED SECTION(".text.iwram");

void BlendRgb5PaletteBank(u16 * destination, u16 const * first, u16 const * second,
    Rgb5BlendWeights weights)
{
    // The native code uses r11 for a color pair. The ordinary ARM
    // prologue omits that register, so preserve the full set here.
    asm volatile ("stmfd sp!, {r4-r11, lr}" : : : "memory");

    register u32 first_factor asm("r9") = weights.first;
    u32 first_weight = first_factor + 1;
    register u32 second_weight asm("r6") = weights.second + 1;

    // Bank cursors advance by two 16-bit colors, so each pair starts on a word boundary.
    typedef u16 AlignedColor ALIGN(4);
    register AlignedColor * output asm("r0") = destination;
    register AlignedColor const * primary asm("r1") = first;
    register AlignedColor const * secondary asm("r2") = second;
    AlignedColor * end = output + 16;

    register u32 upper_red_blue asm("r5") = 0x7c1f0000;
    register u32 lower_red_blue asm("r4") = upper_red_blue >> 16;
    u32 const upper_green = 0x03e00000;
    u32 const lower_green = 0x03e0;

    // Each iteration blends two RGB555 colors. Keep the packed channel
    // carries and read both input pairs before storing the output.
    do {
        u32 second_pair;
        memcpy(&second_pair, secondary, sizeof(second_pair));
        secondary += 2;

        register u32 rb_second asm("r9") = second_pair & upper_red_blue;
        u32 high_second = (second_pair & upper_green) | (rb_second >> 16);
        register u32 high_sum asm("r12") = high_second * second_weight;
        // Finish the upper product before fetching the other color pair.
        asm ("" : : "r"(high_sum) : "memory");

        u32 colors;
        memcpy(&colors, primary, sizeof(colors));
        register u32 first_pair asm("r11") = colors;
        primary += 2;
        register u32 rb_first asm("r9") = first_pair & upper_red_blue;
        register u32 first_upper_green asm("r3") = first_pair & upper_green;
        register u32 high_first asm("r14") = first_upper_green | (rb_first >> 16);

        u32 low_second = (second_pair & lower_red_blue) | ((second_pair & lower_green) << 16);
        register u32 low_sum asm("r9") = low_second * second_weight;
        high_sum += high_first * first_weight;
        // Keep both partial sums in registers while reusing the first pair.
        asm ("" : : "r"(high_sum), "r"(low_sum));

        register u32 first_lower_rb asm("r3") = first_pair & lower_red_blue;
        first_pair &= lower_green;
        register u32 low_first asm("r14") = first_lower_rb | (first_pair << 16);

        u32 high = ((high_sum << 11) & upper_red_blue) | ((high_sum >> 5) & upper_green);
        register u32 low_product asm("r12") = low_first * first_weight + low_sum;
        register u32 rb_low asm("r9") = (low_product >> 5) & lower_red_blue;
        // Extract red and blue before shifting the lower green channel.
        asm ("" : : "r"(rb_low));
        register u32 green_low asm("r3") = low_product >> 21;
        u32 pair = high | (rb_low | (green_low & lower_green));
        memcpy(output, &pair, sizeof(pair));
        output += 2;
    } while (output != end);

    asm volatile ("ldmfd sp!, {r4-r11, lr}\n\tbx lr" : : : "memory");
}