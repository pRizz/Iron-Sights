/* Included by test_ads.c: Dual Wield ADS (FORK-108). With a gun in each hand,
 * ADS turns the view like one gun's but keeps both guns at the hip: no sight
 * pose, hands or scope, a slight zoom, and half the ADS accuracy bonus. */
static void dualAdsHold(GUNHAND hand, ITEM_IDS item)
{
    g_CurrentPlayer->hand_item[hand] = item;
}

static void testDualAdsSetting(void)
{
    s32 value = -1;
    const s32 opt = portOptFind("dual_ads");

    /* On by default, and the ini and menu paths reach the setting. */
    assert(opt >= 0 && portOptCategoryOf(opt) == PORTOPT_CAT_GAMEPLAY);
    assert(strcmp(portOptLabel(opt), "Dual Wield ADS\n") == 0);
    assert(portJoyPortOptionGet("dual_ads", &value) && value == PORT_DUAL_ADS_DEFAULT && value == 1);
    assert(portJoyPortSetOption("dual_ads", "0") && portJoyPortOptionGet("dual_ads", &value) && value == 0);
    assert(portJoyPortOptionSet("dual_ads", 1) && portJoyPortOptionGet("dual_ads", &value) && value == 1);

    /* The pure rule: one gun's blend counts in full, two guns' by their share. */
    assert(portAdsAccuracyBlendFor(1.0f, 0.0f) == 1.0f);
    assert(portAdsAccuracyBlendFor(0.0f, 1.0f) == PORT_DUAL_ADS_ACCURACY_SHARE);
    assert(portAdsAccuracyBlendFor(0.0f, 0.0f) == 0.0f);
}

static void testDualAdsOff(void)
{
    /* Arrange: two pistols, the setting off. */
    portJoyPortOptionSet("dual_ads", 0);
    dualAdsHold(GUNLEFT, ITEM_WPPKSIL);

    /* Act/assert: Aim is the original red reticle, and the ADS key does nothing. */
    normalAim(1, 1, 0);
    assert(g_CurrentPlayer->insightaimmode && !portAdsActive() && !portAdsDualActive());
    normalAim(0, 0, 0);
    pollAds(0, 1);
    assert(!portAdsActive() && portAdsDualBlend() == 0.0f);
    pollAds(0, 0);
    portJoyPortOptionSet("dual_ads", 1);
}

static void testDualAdsRaise(void)
{
    s32 state;

    /* Arrange: two pistols at the hip. */
    dualAdsHold(GUNLEFT, ITEM_WPPKSIL);
    g_GlobalTimerDelta = 4.5f;

    /* Act: hold Aim. */
    normalAim(1, 1, 0);

    /* Assert: ADS, not the moving reticle, walking at half speed with the
     * two-gun zoom, whatever the right gun's own ADS zoom is. */
    assert(portAdsActive() && portAdsDualActive() && !g_CurrentPlayer->insightaimmode);
    assert(portJoyPortMoveScale(0) == 0.5f);
    assert(portAdsFovScale() == PORT_DUAL_ADS_FOV_SCALE && PORT_DUAL_ADS_FOV_SCALE > 0.75f);

    /* The blend eases over the same 150 ms, and nothing that follows one
     * gun's sight pose moves: both guns stay at the hip. */
    portAdsTick();
    assert(portAdsDualBlend() == 0.5f && portAdsBlend() == 0.0f && portAdsScopeBlend() == 0.0f);
    assert(nearlyEqual(portAdsSpreadScale(ITEM_WPPKSIL), 0.875f));
    portAdsTick();
    assert(portAdsDualBlend() == 1.0f && portAdsBlend() == 0.0f);

    /* Half the bonus of one gun's 50%, for either hand's gun; never shotguns. */
    assert(nearlyEqual(portAdsSpreadScale(ITEM_WPPKSIL), 0.75f));
    assert(nearlyEqual(portAdsRecoilScale(ITEM_WPPKSIL), 0.75f));
    assert(portAdsSpreadScale(ITEM_SHOTGUN) == 1.0f);

    /* A reload or switch has no sight pose to drop, so the view stays aimed. */
    for (state = GUN_ANIM_STATE_SWITCH_LOWER; state <= GUN_ANIM_STATE_RELOAD_RAISE; state++)
    {
        g_CurrentPlayer->hands[GUNRIGHT].weapon_action_state = state;
        assert(portAdsDualActive() && portAdsDualBlend() == 1.0f);
    }
    g_CurrentPlayer->hands[GUNRIGHT].weapon_action_state = GUN_ANIM_STATE_IDLE;
}

/* Entered settled in two-gun ADS, Aim held. */
static void testDualAdsHandChange(void)
{
    /* Putting the left gun away: the sight pose starts from the hip, never
     * from the two-gun blend, and takes the gun's own zoom. */
    dualAdsHold(GUNLEFT, ITEM_UNARMED);
    assert(portAdsActive() && !portAdsDualActive());
    assert(portAdsBlend() == 0.0f && portAdsDualBlend() == 0.0f);
    assert(portAdsFovScale() == 0.75f);
    portAdsTick();
    assert(portAdsBlend() == 0.5f && portAdsDualBlend() == 0.0f);

    /* Taking it up again: the pose drops at once, and the zoom eases in. */
    dualAdsHold(GUNLEFT, ITEM_WPPKSIL);
    assert(portAdsBlend() == 0.0f && portAdsDualBlend() == 0.0f);
    portAdsTick();
    assert(portAdsBlend() == 0.0f && portAdsDualBlend() == 0.5f);

    /* With Hip-Fire Arms off, long guns' generated arms follow the sight
     * pose only: none here (on, testHipArmsDual). */
    portJoyPortOptionSet("hip_arms", 0);
    dualAdsHold(GUNRIGHT, ITEM_AK47);
    dualAdsHold(GUNLEFT, ITEM_AK47);
    portAdsTick();
    assert(portAdsDualBlend() == 1.0f && portAdsHandAlpha(ITEM_AK47) == 0.0f);
    dualAdsHold(GUNRIGHT, ITEM_WPPKSIL);
    dualAdsHold(GUNLEFT, ITEM_WPPKSIL);
    portJoyPortOptionSet("hip_arms", PORT_HIP_ARMS_DEFAULT);
}

/* Entered in two-gun ADS, Aim held. */
static void testDualAdsGates(void)
{
    s32 item;

    /* The tank and frozen controls keep their own aim. */
    g_PlayerIsInTank = 1;
    assert(!portAdsActive() && !portAdsDualActive() && portAdsDualBlend() == 0.0f);
    g_PlayerIsInTank = 0;
    controlsLive = 0;
    assert(!portAdsDualActive() && portAdsDualBlend() == 0.0f);
    controlsLive = 1;

    /* Pairs follow the right hand: the guns ADS supports singly, no gadgets. */
    for (item = ITEM_UNARMED; item <= ITEM_CAMERA; item++)
    {
        dualAdsHold(GUNRIGHT, item);
        assert(!!portAdsDualActive() == ((item >= ITEM_WPPK && item <= ITEM_WATCHLASER)
            || item == ITEM_GRENADELAUNCH || item == ITEM_ROCKETLAUNCH || item == ITEM_THROWKNIFE
            || item == ITEM_TASER));
    }
    dualAdsHold(GUNRIGHT, ITEM_REMOTEMINE);
    dualAdsHold(GUNLEFT, ITEM_REMOTEMINE);
    normalAim(0, 0, 0);
    normalAim(1, 1, 0);
    assert(g_CurrentPlayer->insightaimmode && !portAdsActive());
    normalAim(0, 0, 0);
    dualAdsHold(GUNRIGHT, ITEM_WPPKSIL);
    dualAdsHold(GUNLEFT, ITEM_WPPKSIL);

    /* Each player aims alone. */
    normalAim(1, 1, 0);
    selectPlayer(1);
    dualAdsHold(GUNLEFT, ITEM_WPPKSIL);
    assert(!portAdsActive() && !portAdsDualActive());
    selectPlayer(0);
    dualAdsHold(GUNLEFT, ITEM_WPPKSIL);
    assert(portAdsDualActive());
    normalAim(0, 0, 0);
}

static void testDualAdsRates(void)
{
    const s32 rates[] = { 30, 60, 120, 240 };
    s32 i, tick;

    /* The zoom's blend settles in a second or less at every tick rate, raised
     * by the dedicated ADS key too, and two launchers take the pistols' 150 ms. */
    for (i = 0; i < 4; i++)
    {
        g_GlobalTimerDelta = 60.0f / rates[i];
        pollAds(0, 1);
        for (tick = 0; tick < rates[i]; tick++) portAdsTick();
        assert(portAdsDualBlend() == 1.0f && portAdsBlend() == 0.0f);
        pollAds(0, 0);
        assert(!portAdsDualActive());
        for (tick = 0; tick < rates[i]; tick++) portAdsTick();
        assert(portAdsDualBlend() == 0.0f);
    }
    dualAdsHold(GUNRIGHT, ITEM_ROCKETLAUNCH);
    dualAdsHold(GUNLEFT, ITEM_ROCKETLAUNCH);
    g_GlobalTimerDelta = 4.5f;
    pollAds(0, 1);
    portAdsTick();
    portAdsTick();
    assert(portAdsDualBlend() == 1.0f && portAdsBlend() == 0.0f);
    pollAds(0, 0);
    portAdsTick();
    portAdsTick();
    assert(portAdsDualBlend() == 0.0f);
}

static void testDualAds(void)
{
    selectPlayer(0);
    pollAds(0, 0);
    normalAim(0, 0, 0);
    g_GlobalTimerDelta = 9.0f;
    portAdsTick();

    testDualAdsSetting();
    testDualAdsOff();
    testDualAdsRaise();
    testDualAdsHandChange();
    testDualAdsGates();
    testDualAdsRates();

    /* Leave one gun at the hip, as the checks after this one expect. */
    selectPlayer(0);
    portAdsTick();
    assert(portAdsBlend() == 0.0f && portAdsDualBlend() == 0.0f && !portAdsActive());
}
