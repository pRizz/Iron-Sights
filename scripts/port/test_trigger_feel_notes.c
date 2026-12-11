/* Included by test_trigger_feel.c: which pad and button fire for each
 * player, and the gun the player fires (FORK-127). */
static PortTrigGun pistolGun(void)
{
    const PortTrigGun gun = {ITEM_WPPK, 1, 0, 0, ITEM_WPPK, 0};
    return gun;
}

static void test_note_gun_reaches_slot(void)
{
    // Arrange
    portTrigNotesReset();
    const PortTrigGun noted = pistolGun();
    portTrigNoteGun(0, &noted);
    portTrigNoteFireStyle(0, CONTROLLER_CONFIG_HONEY, 0, -1);
    uint16_t mask = 0;
    PortTrigGun gun;
    memset(&gun, 0, sizeof gun);

    // Act
    const int32_t player = portTrigSlotFire(0, &mask, &gun);

    // Assert
    EXPECT(player == 0);
    EXPECT(mask == Z_TRIG);
    EXPECT(gun.item == ITEM_WPPK && gun.canFire == 1);
}

static void test_fire_on_a_reports_no_mask(void)
{
    // Arrange: 1.3 fires with A.
    portTrigNotesReset();
    const PortTrigGun noted = pistolGun();
    portTrigNoteGun(0, &noted);
    portTrigNoteFireStyle(0, CONTROLLER_CONFIG_KISSY, 0, -1);
    uint16_t mask = 0xFFFF;
    PortTrigGun gun;

    // Act
    const int32_t player = portTrigSlotFire(0, &mask, &gun);

    // Assert
    EXPECT(player == -1);
}

static void test_second_pad_style_maps_to_its_slot(void)
{
    // Arrange: 2.3 with a second pad in slot 1.
    portTrigNotesReset();
    const PortTrigGun noted = pistolGun();
    portTrigNoteGun(0, &noted);
    portTrigNoteFireStyle(0, CONTROLLER_CONFIG_DOMINO, 0, 1);
    uint16_t mask = 0;
    PortTrigGun gun;

    // Act
    const int32_t fromOwn = portTrigSlotFire(0, &mask, &gun);
    const int32_t fromSecond = portTrigSlotFire(1, &mask, &gun);

    // Assert
    EXPECT(fromOwn == -1);
    EXPECT(fromSecond == 0 && mask == Z_TRIG);
}

static void test_twin_stick_fires_with_left_trigger_on_own_pad(void)
{
    // Arrange: 2.4 read from one pad's two sticks; its Z is pad 1's R.
    portTrigNotesReset();
    const PortTrigGun noted = pistolGun();
    portTrigNoteGun(0, &noted);
    portTrigNoteFireStyle(0, CONTROLLER_CONFIG_GOODHEAD, 1, -1);
    uint16_t mask = 0;
    PortTrigGun gun;

    // Act
    const int32_t player = portTrigSlotFire(0, &mask, &gun);

    // Assert
    EXPECT(player == 0 && mask == R_TRIG);
}

static void test_two_one_fires_with_own_z(void)
{
    // Arrange: 2.1 and 2.2 fire with the first pad's Z.
    portTrigNotesReset();
    const PortTrigGun noted = pistolGun();
    portTrigNoteGun(1, &noted);
    portTrigNoteFireStyle(1, CONTROLLER_CONFIG_PLENTY, 0, 3);
    uint16_t mask = 0;
    PortTrigGun gun;

    // Act
    const int32_t player = portTrigSlotFire(1, &mask, &gun);

    // Assert
    EXPECT(player == 1 && mask == Z_TRIG);
}
