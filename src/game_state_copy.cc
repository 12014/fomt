#include "game_state.hh"

asm_unified(
    "    .include \"asm/macro.inc\"\n"
    "    .syntax unified\n"
    "    .thumb\n"
    "    .text\n"
    "\n"
    "    thumb_func_start __18GameStateSaveImageRC18GameStateSaveImage\n"
    "__18GameStateSaveImageRC18GameStateSaveImage: @ 0x080D4178\n"
    "\tpush {r4, r5, r6, r7, lr}\n"
    "\tmov r7, sl\n"
    "\tmov r6, sb\n"
    "\tmov r5, r8\n"
    "\tpush {r5, r6, r7}\n"
    "\tsub sp, #8\n"
    "\tadds r5, r0, #0\n"
    "\tadds r6, r1, #0\n"
    "\tldrb r3, [r6]\n"
    "\tlsls r1, r3, #0x1f\n"
    "\tlsrs r1, r1, #0x1f\n"
    "\tldrb r2, [r5]\n"
    "\tmovs r4, #2\n"
    "\trsbs r4, r4, #0\n"
    "\tadds r0, r4, #0\n"
    "\tands r0, r2\n"
    "\torrs r0, r1\n"
    "\tmovs r1, #2\n"
    "\tands r1, r3\n"
    "\tmovs r2, #3\n"
    "\trsbs r2, r2, #0\n"
    "\tands r0, r2\n"
    "\torrs r0, r1\n"
    "\tmovs r1, #4\n"
    "\tands r1, r3\n"
    "\tsubs r2, #2\n"
    "\tands r0, r2\n"
    "\torrs r0, r1\n"
    "\tmovs r1, #8\n"
    "\tands r1, r3\n"
    "\tsubs r2, #4\n"
    "\tands r0, r2\n"
    "\torrs r0, r1\n"
    "\tmovs r1, #0x10\n"
    "\tands r1, r3\n"
    "\tsubs r2, #8\n"
    "\tands r0, r2\n"
    "\torrs r0, r1\n"
    "\tstrb r0, [r5]\n"
    "\tldrh r0, [r6]\n"
    "\tmovs r1, #0xff\n"
    "\tlsls r1, r1, #5\n"
    "\tands r1, r0\n"
    "\tldrh r2, [r5]\n"
    "\tldr r0, .L080D441C @ =0xFFFFE01F\n"
    "\tands r0, r2\n"
    "\torrs r0, r1\n"
    "\tstrh r0, [r5]\n"
    "\tldr r2, [r6]\n"
    "\tmovs r0, #0xf8\n"
    "\tlsls r0, r0, #0xa\n"
    "\tands r2, r0\n"
    "\tldr r0, [r5]\n"
    "\tldr r1, .L080D4420 @ =0xFFFC1FFF\n"
    "\tands r0, r1\n"
    "\torrs r0, r2\n"
    "\tstr r0, [r5]\n"
    "\tldrh r0, [r6, #2]\n"
    "\tmovs r1, #0xfe\n"
    "\tlsls r1, r1, #1\n"
    "\tands r1, r0\n"
    "\tldrh r2, [r5, #2]\n"
    "\tldr r0, .L080D4424 @ =0xFFFFFE03\n"
    "\tands r0, r2\n"
    "\torrs r0, r1\n"
    "\tstrh r0, [r5, #2]\n"
    "\tldrb r2, [r6, #3]\n"
    "\tmovs r1, #0x7e\n"
    "\tands r1, r2\n"
    "\tldrb r3, [r5, #3]\n"
    "\tmovs r0, #0x7f\n"
    "\trsbs r0, r0, #0\n"
    "\tands r0, r3\n"
    "\torrs r0, r1\n"
    "\tlsrs r2, r2, #7\n"
    "\tlsls r2, r2, #7\n"
    "\tmovs r1, #0x7f\n"
    "\tands r0, r1\n"
    "\torrs r0, r2\n"
    "\tstrb r0, [r5, #3]\n"
    "\tldrb r0, [r6, #4]\n"
    "\tlsls r0, r0, #0x1f\n"
    "\tlsrs r0, r0, #0x1f\n"
    "\tldrb r1, [r5, #4]\n"
    "\tands r4, r1\n"
    "\torrs r4, r0\n"
    "\tstrb r4, [r5, #4]\n"
    "\tadds r1, r5, #0\n"
    "\tadds r1, #8\n"
    "\tadds r0, r6, #0\n"
    "\tadds r0, #8\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tadds r0, r5, #0\n"
    "\tadds r0, #0x14\n"
    "\tadds r1, r6, #0\n"
    "\tadds r1, #0x14\n"
    "\tbl __4FarmRC4Farm\n"
    "\tldr r1, .L080D4428 @ =0x00001AA8\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tbl __12MoneyAccountRC12MoneyAccount\n"
    "\tldr r1, .L080D442C @ =0x00001BD8\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tbl __6FarmerRC6Farmer\n"
    "\tldr r1, .L080D4430 @ =0x00001C70\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tbl __3DogRC3Dog\n"
    "\tmovs r0, #0xe5\n"
    "\tlsls r0, r0, #5\n"
    "\tadds r1, r5, r0\n"
    "\tadds r0, r0, r6\n"
    "\tmov ip, r0\n"
    "\tmovs r0, #0\n"
    "\tstr r0, [r1]\n"
    "\tmov r0, ip\n"
    "\tldr r7, [r0]\n"
    "\tldr r2, .L080D4434 @ =0x00001CA4\n"
    "\tadds r0, r6, r2\n"
    "\tadds r4, r0, r7\n"
    "\tadds r2, r0, #0\n"
    "\tldr r0, .L080D4434 @ =0x00001CA4\n"
    "\tadds r3, r5, r0\n"
    "\tcmp r2, r4\n"
    "\tbeq .L080D428E\n"
    ".L080D427E:\n"
    "\tcmp r3, #0\n"
    "\tbeq .L080D4286\n"
    "\tldrb r0, [r2]\n"
    "\tstrb r0, [r3]\n"
    ".L080D4286:\n"
    "\tadds r2, #1\n"
    "\tadds r3, #1\n"
    "\tcmp r2, r4\n"
    "\tbne .L080D427E\n"
    ".L080D428E:\n"
    "\tstr r7, [r1]\n"
    "\tadds r0, r1, #0\n"
    "\tadds r0, #0x24\n"
    "\tmov r1, ip\n"
    "\tadds r1, #0x24\n"
    "\tmovs r2, #6\n"
    "\tbl memcpy\n"
    "\tldr r1, .L080D4438 @ =0x00001CCC\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tmovs r2, #6\n"
    "\tbl memcpy\n"
    "\tldr r1, .L080D443C @ =0x00001CD4\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tbl __13NpcCollectionRC13NpcCollection\n"
    "\tldr r1, .L080D4440 @ =0x0000214C\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tbl __14GameEventStateRC14GameEventState\n"
    "\tldr r0, .L080D4444 @ =0x000021CC\n"
    "\tadds r4, r5, r0\n"
    "\tadds r0, r0, r6\n"
    "\tmov ip, r0\n"
    "\tldr r0, [r0]\n"
    "\tstr r0, [r4]\n"
    "\tmov r1, ip\n"
    "\tldr r0, [r1, #4]\n"
    "\tstr r0, [r4, #4]\n"
    "\tldr r3, .L080D4448 @ =0x000021D4\n"
    "\tadds r2, r5, r3\n"
    "\tmovs r3, #7\n"
    "\tldr r0, .L080D4448 @ =0x000021D4\n"
    "\tadds r1, r6, r0\n"
    "\tmovs r7, #1\n"
    "\trsbs r7, r7, #0\n"
    ".L080D42DE:\n"
    "\tldrb r0, [r1]\n"
    "\tstrb r0, [r2]\n"
    "\tadds r2, #1\n"
    "\tadds r1, #1\n"
    "\tsubs r3, #1\n"
    "\tcmp r3, r7\n"
    "\tbne .L080D42DE\n"
    "\tadds r3, r4, #0\n"
    "\tadds r3, #0x10\n"
    "\tmovs r1, #3\n"
    "\tmov r2, ip\n"
    "\tadds r2, #0x10\n"
    "\tadds r7, r4, #0\n"
    "\tadds r7, #0x14\n"
    "\tmovs r0, #0x14\n"
    "\tadd r0, ip\n"
    "\tmov r8, r0\n"
    "\tmovs r0, #0x24\n"
    "\tadds r0, r0, r4\n"
    "\tmov sb, r0\n"
    "\tmovs r0, #0x24\n"
    "\tadd r0, ip\n"
    "\tmov sl, r0\n"
    "\tadds r4, #0x34\n"
    "\tstr r4, [sp]\n"
    "\tmov r4, ip\n"
    "\tadds r4, #0x34\n"
    "\tstr r4, [sp, #4]\n"
    "\tmovs r4, #1\n"
    "\trsbs r4, r4, #0\n"
    ".L080D431A:\n"
    "\tldrb r0, [r2]\n"
    "\tstrb r0, [r3]\n"
    "\tadds r3, #1\n"
    "\tadds r2, #1\n"
    "\tsubs r1, #1\n"
    "\tcmp r1, r4\n"
    "\tbne .L080D431A\n"
    "\tadds r0, r7, #0\n"
    "\tmov r1, r8\n"
    "\tbl strcpy\n"
    "\tmov r0, sb\n"
    "\tmov r1, sl\n"
    "\tbl strcpy\n"
    "\tldr r0, [sp]\n"
    "\tldr r1, [sp, #4]\n"
    "\tbl strcpy\n"
    "\tldr r0, .L080D444C @ =0x00002210\n"
    "\tadds r1, r5, r0\n"
    "\tadds r0, r6, r0\n"
    "\tldr r0, [r0]\n"
    "\tstr r0, [r1]\n"
    "\tldr r1, .L080D4450 @ =0x00002214\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tldr r2, .L080D4454 @ =0x00000A08\n"
    "\tbl memcpy\n"
    "\tldr r1, .L080D4458 @ =0x00002C1C\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldr r0, .L080D445C @ =0x00002C4C\n"
    "\tadds r1, r5, r0\n"
    "\tadds r0, r6, r0\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldr r0, [r0]\n"
    "\tstr r0, [r1]\n"
    "\tldr r0, .L080D4460 @ =0x00002C74\n"
    "\tadds r1, r5, r0\n"
    "\tadds r0, r6, r0\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tmovs r1, #0xb2\n"
    "\tlsls r1, r1, #6\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tmovs r2, #0xec\n"
    "\tlsls r2, r2, #1\n"
    "\tbl memcpy\n"
    "\tldr r1, .L080D4464 @ =0x00002E58\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tmovs r2, #0xc5\n"
    "\tlsls r2, r2, #3\n"
    "\tbl memcpy\n"
    "\tmovs r0, #0xd2\n"
    "\tlsls r0, r0, #6\n"
    "\tadds r1, r5, r0\n"
    "\tadds r0, r6, r0\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldm r0!, {r2, r3}\n"
    "\tstm r1!, {r2, r3}\n"
    "\tldr r1, .L080D4468 @ =0x00003494\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldr r0, .L080D446C @ =0x000034C4\n"
    "\tadds r1, r6, r0\n"
    "\tldrb r1, [r1]\n"
    "\tadds r0, r5, r0\n"
    "\tstrb r1, [r0]\n"
    "\tldr r0, .L080D4470 @ =0x000034C5\n"
    "\tadds r1, r6, r0\n"
    "\tldrb r1, [r1]\n"
    "\tadds r0, r5, r0\n"
    "\tstrb r1, [r0]\n"
    "\tldr r0, .L080D4474 @ =0x000034C8\n"
    "\tadds r1, r5, r0\n"
    "\tadds r0, r6, r0\n"
    "\tldm r0!, {r2, r3, r4}\n"
    "\tstm r1!, {r2, r3, r4}\n"
    "\tldr r0, [r0]\n"
    "\tstr r0, [r1]\n"
    "\tldr r0, .L080D4478 @ =0x000034D8\n"
    "\tadds r1, r5, r0\n"
    "\tadds r0, r6, r0\n"
    "\tldr r0, [r0]\n"
    "\tstr r0, [r1]\n"
    "\tldr r1, .L080D447C @ =0x000034DC\n"
    "\tadds r0, r5, r1\n"
    "\tadds r1, r6, r1\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tldm r1!, {r2, r3, r4}\n"
    "\tstm r0!, {r2, r3, r4}\n"
    "\tadds r0, r5, #0\n"
    "\tadd sp, #8\n"
    "\tpop {r3, r4, r5}\n"
    "\tmov r8, r3\n"
    "\tmov sb, r4\n"
    "\tmov sl, r5\n"
    "\tpop {r4, r5, r6, r7}\n"
    "\tpop {r1}\n"
    "\tbx r1\n"
    "\t.align 2, 0\n"
    ".L080D441C: .word 0xFFFFE01F\n"
    ".L080D4420: .word 0xFFFC1FFF\n"
    ".L080D4424: .word 0xFFFFFE03\n"
    ".L080D4428: .word 0x00001AA8\n"
    ".L080D442C: .word 0x00001BD8\n"
    ".L080D4430: .word 0x00001C70\n"
    ".L080D4434: .word 0x00001CA4\n"
    ".L080D4438: .word 0x00001CCC\n"
    ".L080D443C: .word 0x00001CD4\n"
    ".L080D4440: .word 0x0000214C\n"
    ".L080D4444: .word 0x000021CC\n"
    ".L080D4448: .word 0x000021D4\n"
    ".L080D444C: .word 0x00002210\n"
    ".L080D4450: .word 0x00002214\n"
    ".L080D4454: .word 0x00000A08\n"
    ".L080D4458: .word 0x00002C1C\n"
    ".L080D445C: .word 0x00002C4C\n"
    ".L080D4460: .word 0x00002C74\n"
    ".L080D4464: .word 0x00002E58\n"
    ".L080D4468: .word 0x00003494\n"
    ".L080D446C: .word 0x000034C4\n"
    ".L080D4470: .word 0x000034C5\n"
    ".L080D4474: .word 0x000034C8\n"
    ".L080D4478: .word 0x000034D8\n"
    ".L080D447C: .word 0x000034DC\n"
);

GameStateSaveImage::~GameStateSaveImage()
{
}

GameEventState::GameEventState(GameEventState const & other)
{
    u16 * destination = registered_variables.values;
    u32 count = other.registered_variables.count;
    u16 const * first = other.registered_variables.values;
    // Form the byte displacement before adding the list base.
    u16 const * last = reinterpret_cast<u16 const *>(
        count * sizeof(*first) + reinterpret_cast<uptr>(first));
    if (last != first)
        memmove(destination, first,
            reinterpret_cast<u8 const *>(last) - reinterpret_cast<u8 const *>(first));
    registered_variables.count = count;
    active_romance_event = other.active_romance_event;

    karen_purple_heart_event_choice = other.karen_purple_heart_event_choice;
    karen_nickname_event_state = other.karen_nickname_event_state;
    popuri_blue_heart_event_choice = other.popuri_blue_heart_event_choice;
    popuri_yellow_heart_event_choice = other.popuri_yellow_heart_event_choice;
    popuri_nickname_event_state = other.popuri_nickname_event_state;

    ann_purple_heart_event_choice = other.ann_purple_heart_event_choice;
    ann_blue_heart_event_choice = other.ann_blue_heart_event_choice;
    ann_yellow_heart_event_choice = other.ann_yellow_heart_event_choice;
    ann_nickname_event_state = other.ann_nickname_event_state;
    mary_purple_heart_event_choice = other.mary_purple_heart_event_choice;
    mary_nickname_event_state = other.mary_nickname_event_state;
    elli_blue_heart_event_choice = other.elli_blue_heart_event_choice;
    elli_nickname_event_state = other.elli_nickname_event_state;
    rick_karen_wedding_attendance_deferred = other.rick_karen_wedding_attendance_deferred;
    rick_karen_wedding_missed = other.rick_karen_wedding_missed;
    popuri_kai_wedding_attendance_deferred = other.popuri_kai_wedding_attendance_deferred;
    popuri_kai_wedding_missed = other.popuri_kai_wedding_missed;
    ann_cliff_wedding_attendance_deferred = other.ann_cliff_wedding_attendance_deferred;
    ann_cliff_wedding_missed = other.ann_cliff_wedding_missed;
    mary_gray_wedding_attendance_deferred = other.mary_gray_wedding_attendance_deferred;
    mary_gray_wedding_missed = other.mary_gray_wedding_missed;
    elli_doctor_wedding_attendance_deferred = other.elli_doctor_wedding_attendance_deferred;
    elli_doctor_wedding_missed = other.elli_doctor_wedding_missed;
    tv_shopping_refrigerator_delivery_state = other.tv_shopping_refrigerator_delivery_state;
    tv_shopping_shelf_delivery_state = other.tv_shopping_shelf_delivery_state;
    tv_shopping_kitchen_delivery_state = other.tv_shopping_kitchen_delivery_state;
    tv_shopping_carpet_delivery_state = other.tv_shopping_carpet_delivery_state;
    tv_shopping_large_bed_delivery_state = other.tv_shopping_large_bed_delivery_state;
    tv_shopping_knife_delivery_state = other.tv_shopping_knife_delivery_state;
    tv_shopping_frying_pan_delivery_state = other.tv_shopping_frying_pan_delivery_state;
    tv_shopping_pot_delivery_state = other.tv_shopping_pot_delivery_state;
    tv_shopping_mixer_delivery_state = other.tv_shopping_mixer_delivery_state;
    tv_shopping_whisk_delivery_state = other.tv_shopping_whisk_delivery_state;
    tv_shopping_rolling_pin_delivery_state = other.tv_shopping_rolling_pin_delivery_state;
    tv_shopping_oven_delivery_state = other.tv_shopping_oven_delivery_state;
    tv_shopping_seasoning_set_delivery_state = other.tv_shopping_seasoning_set_delivery_state;
    tv_shopping_power_berry_delivery_state = other.tv_shopping_power_berry_delivery_state;
    tv_shopping_mirror_delivery_state = other.tv_shopping_mirror_delivery_state;
    tv_shopping_clock_delivery_state = other.tv_shopping_clock_delivery_state;
    popuri_anniversary_event_state = other.popuri_anniversary_event_state;
    popuri_anniversary_morning_reminder_state = other.popuri_anniversary_morning_reminder_state;
    ann_anniversary_event_state = other.ann_anniversary_event_state;
    ann_anniversary_morning_reminder_state = other.ann_anniversary_morning_reminder_state;
    elli_anniversary_event_state = other.elli_anniversary_event_state;
    elli_anniversary_morning_reminder_state = other.elli_anniversary_morning_reminder_state;
    karen_anniversary_event_state = other.karen_anniversary_event_state;
    karen_anniversary_morning_reminder_state = other.karen_anniversary_morning_reminder_state;
    mary_anniversary_event_state = other.mary_anniversary_event_state;
    mary_anniversary_morning_reminder_state = other.mary_anniversary_morning_reminder_state;
    popuri_child_birthday_event_state = other.popuri_child_birthday_event_state;
    ann_child_birthday_event_state = other.ann_child_birthday_event_state;
    elli_child_birthday_event_state = other.elli_child_birthday_event_state;
    karen_child_birthday_event_state = other.karen_child_birthday_event_state;
    mary_child_birthday_event_state = other.mary_child_birthday_event_state;
    popuri_family_event_child_stage_1_state = other.popuri_family_event_child_stage_1_state;
    ann_family_event_child_stage_1_state = other.ann_family_event_child_stage_1_state;
    elli_family_event_child_stage_1_state = other.elli_family_event_child_stage_1_state;
    karen_family_event_child_stage_1_state = other.karen_family_event_child_stage_1_state;
    mary_family_event_child_stage_1_state = other.mary_family_event_child_stage_1_state;
    popuri_family_event_child_stage_2_state = other.popuri_family_event_child_stage_2_state;
    ann_family_event_child_stage_2_state = other.ann_family_event_child_stage_2_state;
    elli_family_event_child_stage_2_state = other.elli_family_event_child_stage_2_state;
    karen_family_event_child_stage_2_state = other.karen_family_event_child_stage_2_state;
    mary_family_event_child_stage_2_state = other.mary_family_event_child_stage_2_state;
    popuri_pregnancy_event_state = other.popuri_pregnancy_event_state;
    ann_pregnancy_event_state = other.ann_pregnancy_event_state;
    elli_pregnancy_event_state = other.elli_pregnancy_event_state;
    karen_pregnancy_event_state = other.karen_pregnancy_event_state;
    mary_pregnancy_event_state = other.mary_pregnancy_event_state;
    popuri_childbirth_event_state = other.popuri_childbirth_event_state;
    ann_childbirth_event_state = other.ann_childbirth_event_state;
    elli_childbirth_event_state = other.elli_childbirth_event_state;
    karen_childbirth_event_state = other.karen_childbirth_event_state;
    mary_childbirth_event_state = other.mary_childbirth_event_state;
    popuri_child_first_steps_event_state = other.popuri_child_first_steps_event_state;
    ann_child_first_steps_event_state = other.ann_child_first_steps_event_state;
    elli_child_first_steps_event_state = other.elli_child_first_steps_event_state;
    karen_child_first_steps_event_state = other.karen_child_first_steps_event_state;
    mary_child_first_steps_event_state = other.mary_child_first_steps_event_state;
    popuri_spouse_collapse_event_state = other.popuri_spouse_collapse_event_state;
    ann_spouse_collapse_event_state = other.ann_spouse_collapse_event_state;
    elli_spouse_collapse_event_state = other.elli_spouse_collapse_event_state;
    karen_spouse_collapse_event_state = other.karen_spouse_collapse_event_state;
    mary_spouse_collapse_event_state = other.mary_spouse_collapse_event_state;
    popuri_child_injury_event_state = other.popuri_child_injury_event_state;
    ann_child_injury_event_state = other.ann_child_injury_event_state;
    elli_child_injury_event_state = other.elli_child_injury_event_state;
    karen_child_injury_event_state = other.karen_child_injury_event_state;
    mary_child_injury_event_state = other.mary_child_injury_event_state;
    barley_foal_offer_event_state = other.barley_foal_offer_event_state;
    barley_horse_year_evaluation_event_state = other.barley_horse_year_evaluation_event_state;
    festival_horse_race_power_berry_obtained = other.festival_horse_race_power_berry_obtained;
    frisbee_tournament_power_berry_obtained = other.frisbee_tournament_power_berry_obtained;

    days_since_failed_horse_year_evaluation = other.days_since_failed_horse_year_evaluation;
    barley_replacement_foal_event_state = other.barley_replacement_foal_event_state;
    unknown_001 = other.unknown_001;
    unknown_002 = other.unknown_002;
    festival_day_announcement_event_state = other.festival_day_announcement_event_state;
    player_collapse_recovery_event_state = other.player_collapse_recovery_event_state;
    rick_and_popuri_rush_to_sick_lillia_event_state = other.rick_and_popuri_rush_to_sick_lillia_event_state;
    rick_and_popuri_sick_lillia_followup_state = other.rick_and_popuri_sick_lillia_followup_state;
    lillia_reads_rods_letter_event_state = other.lillia_reads_rods_letter_event_state;
    rick_confronts_kai_about_popuri_event_state = other.rick_confronts_kai_about_popuri_event_state;
    karen_comforts_lonely_rick_event_state = other.karen_comforts_lonely_rick_event_state;
    popuri_asks_kai_for_necklace_event_state = other.popuri_asks_kai_for_necklace_event_state;
    popuri_plans_lillia_birthday_gift_event_state = other.popuri_plans_lillia_birthday_gift_event_state;
    barley_and_doug_discuss_joannas_phone_call_event_state =
        other.barley_and_doug_discuss_joannas_phone_call_event_state;
    unknown_003 = other.unknown_003;
    unknown_004 = other.unknown_004;
    may_phone_call_with_joanna_event_state = other.may_phone_call_with_joanna_event_state;
    saibara_visits_ellen_event_1_state = other.saibara_visits_ellen_event_1_state;
    saibara_visits_ellen_event_2_state = other.saibara_visits_ellen_event_2_state;
    gray_and_kai_friendship_event_state = other.gray_and_kai_friendship_event_state;
    unknown_005 = other.unknown_005;
    duke_grape_harvest_invitation_event_state = other.duke_grape_harvest_invitation_event_state;
    told_cliff_about_grape_harvest_job = other.told_cliff_about_grape_harvest_job;
    told_gray_about_grape_harvest_job = other.told_gray_about_grape_harvest_job;
    told_basil_about_grape_harvest_job = other.told_basil_about_grape_harvest_job;
    told_jeff_about_grape_harvest_job = other.told_jeff_about_grape_harvest_job;
    told_carter_about_grape_harvest_job = other.told_carter_about_grape_harvest_job;
    cliff_permanent_winery_job_event_state = other.cliff_permanent_winery_job_event_state;
    cliff_winery_employment_status = other.cliff_winery_employment_status;
    duke_and_manna_missing_juice_argument_event_state =
        other.duke_and_manna_missing_juice_argument_event_state;
    manna_flatters_jeff_event_state = other.manna_flatters_jeff_event_state;
    basil_letter_advice_event_state = other.basil_letter_advice_event_state;
    basil_letter_advice_choice = other.basil_letter_advice_choice;
    basil_publishing_award_event_state = other.basil_publishing_award_event_state;
    anna_cooking_lessons_invitation_event_state = other.anna_cooking_lessons_invitation_event_state;
    anna_cooking_lessons_accepted = other.anna_cooking_lessons_accepted;
    anna_cooking_lesson_event_state = other.anna_cooking_lesson_event_state;
    anna_cooking_lessons_completed_count = other.anna_cooking_lessons_completed_count;
    mary_and_gray_book_and_health_event_state = other.mary_and_gray_book_and_health_event_state;
    mary_married_life_and_writing_event_state = other.mary_married_life_and_writing_event_state;
    farm_introduction_and_shipping_tutorial_state = other.farm_introduction_and_shipping_tutorial_state;
    thomas_random_item_request_event_state = other.thomas_random_item_request_event_state;
    thomas_random_item_requested_item_index = other.thomas_random_item_requested_item_index;
    thomas_random_item_request_choice = other.thomas_random_item_request_choice;
    thomas_random_item_request_delivery_state = other.thomas_random_item_request_delivery_state;
    harris_aja_letter_advice_event_state = other.harris_aja_letter_advice_event_state;
    harris_aja_letter_advice_choice = other.harris_aja_letter_advice_choice;
    days_since_harris_aja_letter_advice = other.days_since_harris_aja_letter_advice;
    harris_aja_letter_rejection_followup_state = other.harris_aja_letter_rejection_followup_state;
    ellen_white_flower_legend_event_state = other.ellen_white_flower_legend_event_state;
    ellen_white_flower_discovery_event_state = other.ellen_white_flower_discovery_event_state;
    ellen_grandfathers_hidden_letter_event_state = other.ellen_grandfathers_hidden_letter_event_state;
    ellen_knits_stocking_event_state = other.ellen_knits_stocking_event_state;
    ellen_stocking_yarn_special_response_blocked = other.ellen_stocking_yarn_special_response_blocked;
    unknown_006 = other.unknown_006;
    elli_and_stu_play_together_event_state = other.elli_and_stu_play_together_event_state;
    won_offers_to_buy_jeffs_painting_event_state = other.won_offers_to_buy_jeffs_painting_event_state;
    jeff_and_sasha_store_credit_lesson_event_state = other.jeff_and_sasha_store_credit_lesson_event_state;
    manna_ajas_departure_advice_from_friends_event_state =
        other.manna_ajas_departure_advice_from_friends_event_state;
    lillia_and_sasha_reminisce_about_jeffs_marriage_event_state =
        other.lillia_and_sasha_reminisce_about_jeffs_marriage_event_state;
    karen_and_duke_drinking_contest_event_state = other.karen_and_duke_drinking_contest_event_state;
    won_and_karen_first_meeting_at_zacks_house_event_state =
        other.won_and_karen_first_meeting_at_zacks_house_event_state;
    doctor_reflects_on_parents_and_medical_calling_event_state =
        other.doctor_reflects_on_parents_and_medical_calling_event_state;
    jeff_blood_type_correction_event_state = other.jeff_blood_type_correction_event_state;
    elli_studies_medicine_for_ellens_legs_event_state =
        other.elli_studies_medicine_for_ellens_legs_event_state;
    elli_treats_stus_cold_event_state = other.elli_treats_stus_cold_event_state;
    carter_confessional_dream_predicts_good_fortune_event_state =
        other.carter_confessional_dream_predicts_good_fortune_event_state;
    carter_church_back_door_mushroom_secret_event_state =
        other.carter_church_back_door_mushroom_secret_event_state;
    player_sneaks_past_sleeping_carter_event_state = other.player_sneaks_past_sleeping_carter_event_state;
    cliff_collapses_in_snow_event_state = other.cliff_collapses_in_snow_event_state;
    cliff_collapse_followup_event_state = other.cliff_collapse_followup_event_state;
    cliff_collapse_followup_delay_day_counter = other.cliff_collapse_followup_delay_day_counter;
    cliff_leaves_mineral_town_event_state = other.cliff_leaves_mineral_town_event_state;
    ann_mothers_death_anniversary_event_state = other.ann_mothers_death_anniversary_event_state;
    doug_and_duke_argument_event_state = other.doug_and_duke_argument_event_state;
    doug_and_duke_argument_choice = other.doug_and_duke_argument_choice;
    ann_gives_doug_birthday_present_event_state = other.ann_gives_doug_birthday_present_event_state;
    ann_and_cliff_sibling_comparison_argument_event_state =
        other.ann_and_cliff_sibling_comparison_argument_event_state;
    popuri_brings_customers_to_kais_beach_cafe_event_state =
        other.popuri_brings_customers_to_kais_beach_cafe_event_state;
    kai_returns_for_summer_event_state = other.kai_returns_for_summer_event_state;
    kai_return_greeting_event_state = other.kai_return_greeting_event_state;
    kai_leaves_after_summer_event_state = other.kai_leaves_after_summer_event_state;
    gotz_loses_motivation_event_state = other.gotz_loses_motivation_event_state;
    gotz_work_suspended = other.gotz_work_suspended;
    gotz_regains_motivation_event_state = other.gotz_regains_motivation_event_state;
    gotz_and_harris_patrol_discussion_event_state = other.gotz_and_harris_patrol_discussion_event_state;
    zack_visits_sick_lillia_event_state = other.zack_visits_sick_lillia_event_state;
    zack_gives_fishing_rod_event_state = other.zack_gives_fishing_rod_event_state;
    zack_congratulates_catching_every_fish_event_state =
        other.zack_congratulates_catching_every_fish_event_state;
    won_introduction_event_state = other.won_introduction_event_state;
    won_apple_challenge_event_state = other.won_apple_challenge_event_state;
    won_vase_purchase_event_state = other.won_vase_purchase_event_state;
    unknown_007 = other.unknown_007;
    van_introduction_event_state = other.van_introduction_event_state;
    unknown_008 = other.unknown_008;
    unknown_009 = other.unknown_009;

    // agbcp allocates different spill slots for the packed fields without these
    // ten dead updates. The saved count above is final. No increments are emitted.
    ++count;
    ++count;
    ++count;
    ++count;
    ++count;
    ++count;
    ++count;
    ++count;
    ++count;
    ++count;

    lou_or_ruby_introduction_event_state = other.lou_or_ruby_introduction_event_state;
    unknown_010 = other.unknown_010;
    unknown_011 = other.unknown_011;
    harvest_sprite_tea_party_event_state = other.harvest_sprite_tea_party_event_state;
    harvest_goddess_first_offering_event_state = other.harvest_goddess_first_offering_event_state;
    harvest_goddess_ten_offerings_matchmaking_event_state =
        other.harvest_goddess_ten_offerings_matchmaking_event_state;
    harvest_goddess_chosen_as_favorite_value = other.harvest_goddess_chosen_as_favorite_value;
    harvest_goddess_ten_offerings_power_berry_state = other.harvest_goddess_ten_offerings_power_berry_state;
    harvest_goddess_jewel_exchange_state = other.harvest_goddess_jewel_exchange_state;
    unknown_012 = other.unknown_012;
    kappa_first_cucumber_offering_state = other.kappa_first_cucumber_offering_state;
    collect_power_berry_event_state = other.collect_power_berry_event_state;
    kappa_mystic_berry_reward_state = other.kappa_mystic_berry_reward_state;
    kappa_daily_appearance_event_state = other.kappa_daily_appearance_event_state;
    unk_3F_2 = other.unk_3F_2;
    kappa_jewel_exchange_state = other.kappa_jewel_exchange_state;
    unknown_013 = other.unknown_013;
    unknown_slot_334 = other.unknown_slot_334;
    unknown_014 = other.unknown_014;
    unknown_015 = other.unknown_015;
    golden_lumber_anger_dialogue_variant_state = other.golden_lumber_anger_dialogue_variant_state;
    golden_lumber_anger_event_today_state = other.golden_lumber_anger_event_today_state;
    jewels_of_truth_exchange_retry_state = other.jewels_of_truth_exchange_retry_state;
    jewels_of_truth_found_count = other.jewels_of_truth_found_count;
    jewels_of_truth_reward_state = other.jewels_of_truth_reward_state;
    shooting_star_wish_event_state = other.shooting_star_wish_event_state;
    unknown_016 = other.unknown_016;
    unknown_017 = other.unknown_017;
    achievement_walked_10000_steps_state = other.achievement_walked_10000_steps_state;
    achievement_walked_100000_steps_state = other.achievement_walked_100000_steps_state;
    achievement_walked_1000000_steps_state = other.achievement_walked_1000000_steps_state;
    achievement_walked_10000000_steps_state = other.achievement_walked_10000000_steps_state;
    achievement_walked_100000000_steps_state = other.achievement_walked_100000000_steps_state;
    achievement_walked_1000000000_steps_state = other.achievement_walked_1000000000_steps_state;
    achievement_shipped_10000_items_state = other.achievement_shipped_10000_items_state;
    achievement_shipped_100000_items_state = other.achievement_shipped_100000_items_state;
    achievement_shipped_1000000_items_state = other.achievement_shipped_1000000_items_state;
    achievement_shipped_10000000_items_state = other.achievement_shipped_10000000_items_state;
    achievement_shipped_100000000_items_state = other.achievement_shipped_100000000_items_state;
    achievement_shipped_1000000000_items_state = other.achievement_shipped_1000000000_items_state;
    achievement_shipped_every_item_kind_state = other.achievement_shipped_every_item_kind_state;
    achievement_caught_10000_fish_state = other.achievement_caught_10000_fish_state;
    achievement_caught_100000_fish_state = other.achievement_caught_100000_fish_state;
    achievement_caught_1000000_fish_state = other.achievement_caught_1000000_fish_state;
    achievement_caught_10000000_fish_state = other.achievement_caught_10000000_fish_state;
    achievement_caught_100000000_fish_state = other.achievement_caught_100000000_fish_state;
    achievement_caught_1000000000_fish_state = other.achievement_caught_1000000000_fish_state;
    achievement_caught_every_fish_species_state = other.achievement_caught_every_fish_species_state;
    achievement_reached_spring_mine_b100_state = other.achievement_reached_spring_mine_b100_state;
    achievement_reached_spring_mine_b200_state = other.achievement_reached_spring_mine_b200_state;
    achievement_reached_spring_mine_bottom_state = other.achievement_reached_spring_mine_bottom_state;
    achievement_collected_every_spring_mine_item_state =
        other.achievement_collected_every_spring_mine_item_state;
    achievement_collected_every_lake_mine_item_state = other.achievement_collected_every_lake_mine_item_state;
    unk_49_2 = other.unk_49_2;
    unk_49_4 = other.unk_49_4;
    harvest_goddess_anniversary_and_birthday_event_state =
        other.harvest_goddess_anniversary_and_birthday_event_state;
    harvest_goddess_fiftieth_anniversary_gift_event_state =
        other.harvest_goddess_fiftieth_anniversary_gift_event_state;
    harvest_goddess_child_birthday_event_state = other.harvest_goddess_child_birthday_event_state;
    harvest_goddess_family_evening_event_state = other.harvest_goddess_family_evening_event_state;
    harvest_goddess_player_birthday_event_state = other.harvest_goddess_player_birthday_event_state;
    harvest_goddess_pregnancy_event_state = other.harvest_goddess_pregnancy_event_state;
    harvest_goddess_childbirth_event_state = other.harvest_goddess_childbirth_event_state;
    harvest_goddess_child_first_steps_event_state = other.harvest_goddess_child_first_steps_event_state;
    harvest_goddess_child_injury_event_state = other.harvest_goddess_child_injury_event_state;
    unknown_018 = other.unknown_018;
    unknown_019 = other.unknown_019;
    unknown_020 = other.unknown_020;
    new_year_rice_cake_festival_event_state = other.new_year_rice_cake_festival_event_state;
    unknown_021 = other.unknown_021;
    thanksgiving_gift_exchanged_with_karen = other.thanksgiving_gift_exchanged_with_karen;
    thanksgiving_gift_exchanged_with_popuri = other.thanksgiving_gift_exchanged_with_popuri;
    thanksgiving_gift_exchanged_with_mary = other.thanksgiving_gift_exchanged_with_mary;
    thanksgiving_gift_exchanged_with_elli = other.thanksgiving_gift_exchanged_with_elli;
    thanksgiving_gift_exchanged_with_ann = other.thanksgiving_gift_exchanged_with_ann;
    festival_horse_race_invitation_event_state = other.festival_horse_race_invitation_event_state;
    festival_horse_race_player_entry_selected = other.festival_horse_race_player_entry_selected;
    spring_festival_horse_race_festival_active = other.spring_festival_horse_race_festival_active;
    spring_festival_horse_race_result = other.spring_festival_horse_race_result;
    cooking_festival_invitation_event_state = other.cooking_festival_invitation_event_state;
    cooking_festival_active = other.cooking_festival_active;
    cooking_festival_dish_category = other.cooking_festival_dish_category;
    cooking_festival_completed = other.cooking_festival_completed;
    cooking_festival_player_entered = other.cooking_festival_player_entered;
    cooking_festival_player_dish_rating = other.cooking_festival_player_dish_rating;
    frisbee_tournament_invitation_event_state = other.frisbee_tournament_invitation_event_state;
    frisbee_tournament_player_dog_entry_selected = other.frisbee_tournament_player_dog_entry_selected;
    beach_day_festival_active = other.beach_day_festival_active;
    frisbee_tournament_result = other.frisbee_tournament_result;
    chicken_festival_invitation_event_state = other.chicken_festival_invitation_event_state;
    chicken_festival_player_entry_selected = other.chicken_festival_player_entry_selected;
    chicken_festival_active = other.chicken_festival_active;
    chicken_festival_result = other.chicken_festival_result;
    cow_festival_invitation_event_state = other.cow_festival_invitation_event_state;
    cow_festival_player_entry_selected = other.cow_festival_player_entry_selected;
    cow_festival_session_state = other.cow_festival_session_state;
    cow_festival_player_result = other.cow_festival_player_result;
    fireworks_festival_active = other.fireworks_festival_active;
    fireworks_festival_partner = other.fireworks_festival_partner;
    music_festival_invitation_event_state = other.music_festival_invitation_event_state;
    music_festival_player_performance_accepted = other.music_festival_player_performance_accepted;
    music_festival_active = other.music_festival_active;
    harvest_festival_invitation_event_state = other.harvest_festival_invitation_event_state;
    harvest_festival_active = other.harvest_festival_active;
    harvest_festival_contributed_ingredient_accepted = other.harvest_festival_contributed_ingredient_accepted;
    harvest_festival_session_phase = other.harvest_festival_session_phase;
    unknown_022 = other.unknown_022;
    moon_viewing_festival_event_state = other.moon_viewing_festival_event_state;
    unk_54_7 = other.unk_54_7;
    fall_festival_horse_race_invitation_event_state = other.fall_festival_horse_race_invitation_event_state;
    fall_festival_horse_race_player_entry_selected = other.fall_festival_horse_race_player_entry_selected;
    fall_festival_horse_race_festival_active = other.fall_festival_horse_race_festival_active;
    fall_festival_horse_race_result = other.fall_festival_horse_race_result;
    sheep_festival_invitation_event_state = other.sheep_festival_invitation_event_state;
    sheep_festival_player_entry_selected = other.sheep_festival_player_entry_selected;
    sheep_festival_active = other.sheep_festival_active;
    sheep_festival_result = other.sheep_festival_result;
    pumpkin_festival_may_treat_visit_state = other.pumpkin_festival_may_treat_visit_state;
    pumpkin_festival_stu_treat_visit_state = other.pumpkin_festival_stu_treat_visit_state;
    pumpkin_festival_popuri_treat_visit_state = other.pumpkin_festival_popuri_treat_visit_state;
    pumpkin_festival_farmhouse_spouse_event_state = other.pumpkin_festival_farmhouse_spouse_event_state;
    winter_thanksgiving_popuri_visit_event_state = other.winter_thanksgiving_popuri_visit_event_state;
    winter_thanksgiving_gift_received_from_popuri = other.winter_thanksgiving_gift_received_from_popuri;
    winter_thanksgiving_ann_visit_event_state = other.winter_thanksgiving_ann_visit_event_state;
    winter_thanksgiving_gift_received_from_ann = other.winter_thanksgiving_gift_received_from_ann;
    winter_thanksgiving_elli_visit_event_state = other.winter_thanksgiving_elli_visit_event_state;
    winter_thanksgiving_gift_received_from_elli = other.winter_thanksgiving_gift_received_from_elli;
    winter_thanksgiving_karen_visit_event_state = other.winter_thanksgiving_karen_visit_event_state;

    winter_thanksgiving_gift_received_from_karen = other.winter_thanksgiving_gift_received_from_karen;
    winter_thanksgiving_mary_visit_event_state = other.winter_thanksgiving_mary_visit_event_state;
    winter_thanksgiving_gift_received_from_mary = other.winter_thanksgiving_gift_received_from_mary;
    winter_thanksgiving_farmhouse_spouse_gift_event_state =
        other.winter_thanksgiving_farmhouse_spouse_gift_event_state;
    unknown_slot_449 = other.unknown_slot_449;
    festival_starry_night_host_index = other.festival_starry_night_host_index;
    starry_night_popuri_invitation_handled = other.starry_night_popuri_invitation_handled;
    starry_night_ann_invitation_handled = other.starry_night_ann_invitation_handled;
    starry_night_elli_invitation_handled = other.starry_night_elli_invitation_handled;
    starry_night_karen_invitation_handled = other.starry_night_karen_invitation_handled;
    starry_night_mary_invitation_handled = other.starry_night_mary_invitation_handled;
    starry_night_popuri_event_state = other.starry_night_popuri_event_state;
    starry_night_ann_event_state = other.starry_night_ann_event_state;
    starry_night_elli_event_state = other.starry_night_elli_event_state;
    starry_night_karen_event_state = other.starry_night_karen_event_state;
    starry_night_mary_event_state = other.starry_night_mary_event_state;
    starry_night_farmhouse_spouse_event_state = other.starry_night_farmhouse_spouse_event_state;
    thomas_stocking_delivery_event_state = other.thomas_stocking_delivery_event_state;
    thomas_stocking_gift_selection = other.thomas_stocking_gift_selection;
    new_years_eve_noodle_festival_event_state = other.new_years_eve_noodle_festival_event_state;
    new_year_sunrise_event_state = other.new_year_sunrise_event_state;
    new_year_sunrise_scene_write_marker = other.new_year_sunrise_scene_write_marker;

    recipe_learned_from_lillia = other.recipe_learned_from_lillia;
    recipe_learned_from_barley = other.recipe_learned_from_barley;
    recipe_learned_from_saibara = other.recipe_learned_from_saibara;
    recipe_learned_from_manna = other.recipe_learned_from_manna;
    recipe_learned_from_basil = other.recipe_learned_from_basil;
    recipe_learned_from_harris = other.recipe_learned_from_harris;
    recipe_learned_from_ellen = other.recipe_learned_from_ellen;
    recipe_learned_from_sasha = other.recipe_learned_from_sasha;
    recipe_learned_from_doctor = other.recipe_learned_from_doctor;
    recipe_learned_from_carter = other.recipe_learned_from_carter;
    recipe_learned_from_doug = other.recipe_learned_from_doug;

    recipe_learned_from_kai = other.recipe_learned_from_kai;
    recipe_learned_from_gotz = other.recipe_learned_from_gotz;
    recipe_learned_from_zack = other.recipe_learned_from_zack;
    recipe_learned_from_chef = other.recipe_learned_from_chef;

    gamecube_link_awl_player_profile_level = other.gamecube_link_awl_player_profile_level;

    gamecube_link_awl_child_profile_level = other.gamecube_link_awl_child_profile_level;
    gamecube_link_awl_takakura_profile_level = other.gamecube_link_awl_takakura_profile_level;
    gamecube_link_awl_romana_profile_level = other.gamecube_link_awl_romana_profile_level;
    gamecube_link_awl_lumina_profile_level = other.gamecube_link_awl_lumina_profile_level;
    gamecube_link_awl_sebastian_profile_level = other.gamecube_link_awl_sebastian_profile_level;
    gamecube_link_awl_wally_profile_level = other.gamecube_link_awl_wally_profile_level;
    gamecube_link_awl_chris_profile_level = other.gamecube_link_awl_chris_profile_level;
    gamecube_link_awl_hugh_profile_level = other.gamecube_link_awl_hugh_profile_level;
    gamecube_link_awl_grant_profile_level = other.gamecube_link_awl_grant_profile_level;
    gamecube_link_awl_samantha_profile_level = other.gamecube_link_awl_samantha_profile_level;
    gamecube_link_awl_kate_profile_level = other.gamecube_link_awl_kate_profile_level;
    gamecube_link_awl_galen_profile_level = other.gamecube_link_awl_galen_profile_level;
    gamecube_link_awl_nina_profile_level = other.gamecube_link_awl_nina_profile_level;
    gamecube_link_awl_daryl_profile_level = other.gamecube_link_awl_daryl_profile_level;
    gamecube_link_awl_gustafa_profile_level = other.gamecube_link_awl_gustafa_profile_level;
    gamecube_link_awl_cody_profile_level = other.gamecube_link_awl_cody_profile_level;
    gamecube_link_awl_kassey_profile_level = other.gamecube_link_awl_kassey_profile_level;
    gamecube_link_awl_patrick_profile_level = other.gamecube_link_awl_patrick_profile_level;
    gamecube_link_awl_murrey_profile_level = other.gamecube_link_awl_murrey_profile_level;
    gamecube_link_awl_tim_profile_level = other.gamecube_link_awl_tim_profile_level;
    gamecube_link_awl_lou_or_ruby_profile_level = other.gamecube_link_awl_lou_or_ruby_profile_level;
    gamecube_link_awl_nami_profile_level = other.gamecube_link_awl_nami_profile_level;
    gamecube_link_awl_rock_profile_level = other.gamecube_link_awl_rock_profile_level;
    gamecube_link_awl_griffin_profile_level = other.gamecube_link_awl_griffin_profile_level;
    gamecube_link_awl_muffy_profile_level = other.gamecube_link_awl_muffy_profile_level;
    gamecube_link_awl_carter_profile_level = other.gamecube_link_awl_carter_profile_level;
    gamecube_link_awl_flora_profile_level = other.gamecube_link_awl_flora_profile_level;
    gamecube_link_awl_vesta_profile_level = other.gamecube_link_awl_vesta_profile_level;
    gamecube_link_awl_marlin_profile_level = other.gamecube_link_awl_marlin_profile_level;
    gamecube_link_awl_celia_profile_level = other.gamecube_link_awl_celia_profile_level;
    gamecube_link_awl_hardy_profile_level = other.gamecube_link_awl_hardy_profile_level;
    gamecube_link_awl_van_profile_level = other.gamecube_link_awl_van_profile_level;
    gamecube_link_awl_mooky_profile_level = other.gamecube_link_awl_mooky_profile_level;
    gamecube_link_awl_nak_profile_level = other.gamecube_link_awl_nak_profile_level;
    gamecube_link_awl_nic_profile_level = other.gamecube_link_awl_nic_profile_level;
    gamecube_link_awl_flak_profile_level = other.gamecube_link_awl_flak_profile_level;
    tv_card_collector_chisato_episode_index = other.tv_card_collector_chisato_episode_index;
    tv_my_dear_princess_episode_index = other.tv_my_dear_princess_episode_index;
    tv_dueling_chefs_episode_index = other.tv_dueling_chefs_episode_index;
    tv_fairy_and_me_his_story_episode_index = other.tv_fairy_and_me_his_story_episode_index;
    tv_fairy_and_me_her_story_episode_index = other.tv_fairy_and_me_her_story_episode_index;
    tv_aaron_changes_episode_index = other.tv_aaron_changes_episode_index;
    tv_mechabot_ultror_episode_index = other.tv_mechabot_ultror_episode_index;
    tv_mechabot_ultror_zero_reminder_index = other.tv_mechabot_ultror_zero_reminder_index;
    tv_star_lily_bandit_girl_episode_index = other.tv_star_lily_bandit_girl_episode_index;
    tv_st_emerald_academy_episode_index = other.tv_st_emerald_academy_episode_index;
    tv_mine_research_group_episode_index = other.tv_mine_research_group_episode_index;
    tv_mineral_town_friends_profile_index = other.tv_mineral_town_friends_profile_index;
    tv_harvest_goddess_number_game_progress = other.tv_harvest_goddess_number_game_progress;
    tv_fishing_hour_segment_index = other.tv_fishing_hour_segment_index;

    gamecube_link_van_dialogue_pending = other.gamecube_link_van_dialogue_pending;
    gamecube_link_lou_or_ruby_dialogue_pending = other.gamecube_link_lou_or_ruby_dialogue_pending;
    gamecube_link_ellen_dialogue_pending = other.gamecube_link_ellen_dialogue_pending;
    gamecube_link_barley_dialogue_pending = other.gamecube_link_barley_dialogue_pending;
    gamecube_link_rick_dialogue_pending = other.gamecube_link_rick_dialogue_pending;
    gamecube_link_thomas_dialogue_pending = other.gamecube_link_thomas_dialogue_pending;
    gamecube_link_jeff_dialogue_pending = other.gamecube_link_jeff_dialogue_pending;
    gamecube_link_carter_dialogue_pending = other.gamecube_link_carter_dialogue_pending;
    gamecube_link_gotz_dialogue_pending = other.gamecube_link_gotz_dialogue_pending;
    gamecube_link_harvest_sprites_dialogue_pending = other.gamecube_link_harvest_sprites_dialogue_pending;
    gamecube_link_van_album_unlock_dialogue_pending = other.gamecube_link_van_album_unlock_dialogue_pending;
    gamecube_link_update_in_progress = other.gamecube_link_update_in_progress;
    gamecube_link_lou_or_ruby_recipes_learned = other.gamecube_link_lou_or_ruby_recipes_learned;
    gamecube_link_lou_or_ruby_reward_dialogues_pending =
        other.gamecube_link_lou_or_ruby_reward_dialogues_pending;
    gamecube_link_lou_or_ruby_recipe_unlocks_pending = other.gamecube_link_lou_or_ruby_recipe_unlocks_pending;
    gamecube_link_van_introduction_available = other.gamecube_link_van_introduction_available;
    gamecube_link_lou_or_ruby_introduction_available = other.gamecube_link_lou_or_ruby_introduction_available;
    gamecube_link_vacation_villa_milestone_recorded = other.gamecube_link_vacation_villa_milestone_recorded;
    gamecube_link_all_villagers_max_friendship_milestone_recorded =
        other.gamecube_link_all_villagers_max_friendship_milestone_recorded;
    gamecube_link_all_crops_shipped_milestone_recorded =
        other.gamecube_link_all_crops_shipped_milestone_recorded;
    gamecube_link_all_farm_animals_max_affection_milestone_recorded =
        other.gamecube_link_all_farm_animals_max_affection_milestone_recorded;
    gamecube_link_all_minerals_shipped_milestone_recorded =
        other.gamecube_link_all_minerals_shipped_milestone_recorded;
    gamecube_link_all_fish_species_caught_milestone_recorded =
        other.gamecube_link_all_fish_species_caught_milestone_recorded;
    gamecube_link_one_million_steps_milestone_recorded =
        other.gamecube_link_one_million_steps_milestone_recorded;
    gamecube_link_fifty_years_milestone_recorded = other.gamecube_link_fifty_years_milestone_recorded;
    gamecube_link_ten_thousand_fish_caught_milestone_recorded =
        other.gamecube_link_ten_thousand_fish_caught_milestone_recorded;
    gamecube_link_golden_lumber_on_farm_milestone_recorded =
        other.gamecube_link_golden_lumber_on_farm_milestone_recorded;
    gamecube_link_mountain_and_seaside_cottages_milestone_recorded =
        other.gamecube_link_mountain_and_seaside_cottages_milestone_recorded;
    gamecube_link_mythic_tool_milestone_recorded = other.gamecube_link_mythic_tool_milestone_recorded;
    gamecube_link_level = other.gamecube_link_level;
    jewel_of_truth_from_refrigerator_collected = other.jewel_of_truth_from_refrigerator_collected;
    jewel_of_truth_from_festival_horse_race_prize_exchange_collected =
        other.jewel_of_truth_from_festival_horse_race_prize_exchange_collected;
    jewel_of_truth_purchased_from_won = other.jewel_of_truth_purchased_from_won;
    jewel_of_truth_from_calendar_collected = other.jewel_of_truth_from_calendar_collected;
    jewel_of_truth_from_bookshelf_collected = other.jewel_of_truth_from_bookshelf_collected;
    jewel_of_truth_from_harvest_goddess_math_quiz_collected =
        other.jewel_of_truth_from_harvest_goddess_math_quiz_collected;
    jewel_of_truth_from_dog_house_collected = other.jewel_of_truth_from_dog_house_collected;
    jewel_of_truth_from_street_lamp_collected = other.jewel_of_truth_from_street_lamp_collected;
    jewel_of_truth_from_water_tank_collected = other.jewel_of_truth_from_water_tank_collected;
    golden_lumber_was_on_farm_at_day_start = other.golden_lumber_was_on_farm_at_day_start;
    harvest_goddess_offering_made_today = other.harvest_goddess_offering_made_today;
    harvest_goddess_offering_reward_cycle = other.harvest_goddess_offering_reward_cycle;
    kappa_cucumber_offering_made_today = other.kappa_cucumber_offering_made_today;
    kappa_cucumber_offering_reward_cycle = other.kappa_cucumber_offering_reward_cycle;
    church_confession_used_today = other.church_confession_used_today;
    entered_farmhouse_today = other.entered_farmhouse_today;
    harvest_goddess_marriage_blessing_received = other.harvest_goddess_marriage_blessing_received;
    shared_called_script_argument = other.shared_called_script_argument;

    rick_and_karen_rival_wedding_routing_state = other.rick_and_karen_rival_wedding_routing_state;
    popuri_and_kai_rival_wedding_routing_state = other.popuri_and_kai_rival_wedding_routing_state;
    mary_and_gray_rival_wedding_routing_state = other.mary_and_gray_rival_wedding_routing_state;
    elli_and_doctor_rival_wedding_routing_state = other.elli_and_doctor_rival_wedding_routing_state;
    ann_and_cliff_rival_wedding_routing_state = other.ann_and_cliff_rival_wedding_routing_state;
    festival_moon_viewing_partner_index = other.festival_moon_viewing_partner_index;
    wedding_anniversaries_elapsed = other.wedding_anniversaries_elapsed;
}


NpcCollection::NpcCollection(NpcCollection const & other)
    : paid_inn_order_count(other.paid_inn_order_count),
      unk_00_6(other.unk_00_6),
      library_second_floor_visit_count(other.library_second_floor_visit_count),
      library_second_floor_visited_today(other.library_second_floor_visited_today),
      unk_02_6(other.unk_02_6),
      has_child(other.has_child),
      unk_03_2(other.unk_03_2),
      child(other.child),
      wedding_date(other.wedding_date),
      locations(other.locations),
      lillia(other.lillia),
      rick(other.rick),
      popuri(other.popuri),
      barley(other.barley),
      may(other.may),
      saibara(other.saibara),
      gray(other.gray),
      duke(other.duke),
      manna(other.manna),
      basil(other.basil),
      anna(other.anna),
      mary(other.mary),
      thomas(other.thomas),
      harris(other.harris),
      ellen(other.ellen),
      stu(other.stu),
      jeff(other.jeff),
      sasha(other.sasha),
      karen(other.karen),
      doctor(other.doctor),
      elli(other.elli),
      carter(other.carter),
      cliff(other.cliff),
      doug(other.doug),
      ann(other.ann),
      kai(other.kai),
      gotz(other.gotz),
      zack(other.zack),
      won(other.won),
      gourmet(other.gourmet),
      harvest_goddess(other.harvest_goddess),
      kappa(other.kappa),
      van(other.van),
      lou(other.lou),
      staid(other.staid),
      nappy(other.nappy),
      bold(other.bold),
      chef(other.chef),
      aqua(other.aqua),
      hoggy(other.hoggy),
      timid(other.timid),
      work_targets(other.work_targets),
      days_since_pregnancy_event(other.days_since_pregnancy_event),
      spouse_continues_family_work(other.spouse_continues_family_work)
{
}

// agbcp requires a mutable reference for primitive-array copy initialization.
// This initializes only the destination storage; the source remains read-only.
Farm::Farm(Farm const & other)
    : name(other.name),
      stored_lumber_count(other.stored_lumber_count),
      has_horse(other.has_horse),
      beehive_honey_available(other.beehive_honey_available),
      unk_0010_12(other.unk_0010_12),
      horse_storage(const_cast<HorseStorage &>(other.horse_storage)),
      shipping_bin(other.shipping_bin),
      farm_house(other.farm_house),
      coop(other.coop),
      barn(other.barn),
      field(other.field)
{
}

// The old compiler accepts array copy-initializers through mutable references;
// these initialize destination members without modifying the source arrays.
Barn::Barn(Barn const & other)
    : upgrade_level(other.upgrade_level),
      stored_bushel_count(other.stored_bushel_count),
      unk_1_3(other.unk_1_3),
      unk_1_4(other.unk_1_4),
      stall_bushels(other.stall_bushels),
      pregnancy_stall_bushels(other.pregnancy_stall_bushels),
      has_contest_animal(other.has_contest_animal),
      contest_animal_index(other.contest_animal_index),
      longest_lived_cow_age(other.longest_lived_cow_age),
      longest_lived_sheep_age(other.longest_lived_sheep_age),
      pregnancy_stall_ent_idx(const_cast<Barn &>(other).pregnancy_stall_ent_idx),
      longest_lived_cow_name(other.longest_lived_cow_name),
      longest_lived_sheep_name(other.longest_lived_sheep_name),
      ent(const_cast<Barn &>(other).ent)
{
}

Coop::Coop(Coop const & other)
    : upgrade_level(other.upgrade_level),
      stored_bushel_count(other.stored_bushel_count),
      unk_001_3(other.unk_001_3),
      unk_001_4(other.unk_001_4),
      has_contest_animal(other.has_contest_animal),
      contest_animal_index(other.contest_animal_index),
      longest_lived_chicken_age(other.longest_lived_chicken_age),
      longest_lived_chicken_name(other.longest_lived_chicken_name),
      ent(const_cast<Coop &>(other).ent),
      egg(const_cast<Coop &>(other).egg),
      incubator(const_cast<Coop &>(other).incubator)
{
}

Dog::Dog(Dog const & other)
    : Pet(other), state(other.state), state_data(other.state_data),
      frisbee_record(other.frisbee_record),
      frisbee_throws_today(other.frisbee_throws_today),
      frisbee_gauge_limit(other.frisbee_gauge_limit)
{
}

Animal::Animal(Animal const & other)
    : Actor(other), name(other.name), age(other.age),
      festival_winner(other.festival_winner), brushed(other.brushed),
      talked(other.talked), affection(other.affection)
{
}

Farmer::Farmer(Farmer const & other)
    : name(other.name),
      spouse_nickname(other.spouse_nickname),
      birthday(other.birthday),
      location(other.location),
      unk_2C(other.unk_2C),
      num_power_berries(other.num_power_berries),
      unk_44_04(other.unk_44_04),
      owns_shipping_basket(other.owns_shipping_basket),
      owns_dog_ball(other.owns_dog_ball),
      stamina(other.stamina),
      unk_44_0F(other.unk_44_0F),
      unk_44_17(other.unk_44_17),
      step_count(other.step_count),
      unk_48_1D(other.unk_48_1D),
      consecutive_zero_fatigue_days(other.consecutive_zero_fatigue_days),
      deepest_mine_floor(other.deepest_mine_floor),
      unk_4C_0F(other.unk_4C_0F),
      days_since_first_rucksack_upgrade(other.days_since_first_rucksack_upgrade),
      held_item(other.held_item),
      held_tool(other.held_tool),
      rucksack(other.rucksack)
{
}

Rucksack::Rucksack(Rucksack const & other)
    : items(other.items), tools(other.tools)
{
}

Rucksack::~Rucksack()
{
}

MoneyAccount::MoneyAccount(MoneyAccount const & other)
    : balance(other.balance),
      daily_total_exceeded_five_digits(other.daily_total_exceeded_five_digits),
      balance_exceeded_eight_digits(other.balance_exceeded_eight_digits),
      daily_history(other.daily_history), seasonal_history(other.seasonal_history),
      daily_maximum(other.daily_maximum), seasonal_maximum(other.seasonal_maximum)
{
}

MoneyAccount::~MoneyAccount()
{
}
