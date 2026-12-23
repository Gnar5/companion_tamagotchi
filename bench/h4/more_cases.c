/* Further decisions, added by the firmware side (Dec 23, 2026). The app engineer's cases run first, unchanged;
 * then the exact request that completed a pairing without the code in test 8 on bench 3.3, and the one line of
 * the guard that no real selector result can reach. */
int main(void)
{
    const int denied = BLE_SM_ERR_AUTHREQ;
    const uint8_t seen = 0x2d;   /* bonding, man-in-the-middle protection, Secure Connections, CT2 */

    first_cases();
    int total0 = total, allowed0 = allowed;

    configuration(false, BLE_SM_IO_CAP_DISP_YES_NO, seen, 16, false, denied);    /* the blocker itself */
    configuration(false, BLE_SM_IO_CAP_NO_IO, seen, 16, false, denied);
    configuration(false, BLE_SM_IO_CAP_DISP_ONLY, seen, 16, false, denied);
    configuration(false, BLE_SM_IO_CAP_KEYBOARD_DISP, seen, 16, false, 0);       /* what a phone sends */

    /* A display action with a method other than passkey entry. */
    struct ble_sm_proc p = {
        .flags = BLE_SM_PROC_F_AUTHENTICATED | BLE_SM_PROC_F_SC | BLE_SM_PROC_F_BONDING,
        .pair_alg = BLE_SM_PAIR_ALG_NUMCMP, .key_size = 16
    };
    struct ble_sm_result r = {0};
    check_result(companion_h4_accept(&p, 0, BLE_SM_IOACT_DISP, &r), &r, denied);

    assert(total - total0 == 5 && allowed - allowed0 == 1);
    printf("%d further H4 decisions passed (%d allowed, %d refused)\n", total - total0, allowed - allowed0,
           (total - total0) - (allowed - allowed0));
    return 0;
}
