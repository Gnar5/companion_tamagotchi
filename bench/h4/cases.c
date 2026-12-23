
static int total, allowed;

static void check_result(bool ok, struct ble_sm_result *r, int expected)
{
    assert(ok == (expected == 0));
    assert(r->sm_err == expected);
    assert(r->app_status == (ok ? 0 : BLE_HS_SM_US_ERR(expected)));
    assert(!r->execute);
    assert(r->enc_cb == !ok && r->terminate == !ok && r->keep_bond == !ok);
    if (!ok) {
        events = (struct observed){0};
        ble_sm_process_result(1, r, true);
        assert(events.failure == expected && events.terminated == 1);
        assert(events.removed == 1 && events.freed == 1 && events.reported == 1);
        assert(!events.advanced && !events.stored && !events.passkey);
    }
    total++;
    allowed += ok;
}

static void configuration(bool initiator, uint8_t peer_io, uint8_t auth,
                          uint8_t key_size, bool oob, int expected)
{
    const struct ble_sm_pair_cmd toy = {
        .io_cap = BLE_SM_IO_CAP_DISP_ONLY, .max_enc_key_size = 16,
        .authreq = BLE_SM_PAIR_AUTHREQ_BOND | BLE_SM_PAIR_AUTHREQ_SC | BLE_SM_PAIR_AUTHREQ_MITM
    };
    const struct ble_sm_pair_cmd peer = {
        .io_cap = peer_io, .authreq = auth, .max_enc_key_size = key_size, .oob_data_flag = oob
    };
    struct ble_sm_proc p = { .flags = initiator ? BLE_SM_PROC_F_INITIATOR : 0 };
    struct ble_sm_result r = {0};
    memcpy(p.pair_req + 1, initiator ? &toy : &peer, sizeof toy);
    memcpy(p.pair_rsp + 1, initiator ? &peer : &toy, sizeof toy);
    bool ok = ble_sm_pair_cfg(&p, &r);
    if (peer_io == BLE_SM_IO_CAP_NO_IO) {
        assert(ble_sm_verify_auth_requirements(auth));
        assert(p.pair_alg == BLE_SM_PAIR_ALG_JW && !ok);
    }
    check_result(ok, &r, expected);
}

int main(void)
{
    const int denied = BLE_SM_ERR_AUTHREQ;
    const int keyboard = BLE_SM_IO_CAP_KEYBOARD_DISP;
    const uint8_t full = BLE_SM_PAIR_AUTHREQ_BOND | BLE_SM_PAIR_AUTHREQ_SC | BLE_SM_PAIR_AUTHREQ_MITM;
    assert(!ble_sm_verify_auth_requirements(full & ~BLE_SM_PAIR_AUTHREQ_MITM));
    for (int role = 0; role < 2; role++) {
        for (int io = 0; io <= BLE_SM_IO_CAP_RESERVED; io++) {
            bool can_enter = io == BLE_SM_IO_CAP_KEYBOARD_ONLY || io == keyboard;
            configuration(role, io, full, 16, false, can_enter ? 0 : denied);
        }
        configuration(role, keyboard, full, 15, false, BLE_SM_ERR_ENC_KEY_SZ);
        configuration(role, keyboard, full, 16, true, denied);
        configuration(role, keyboard, full & ~BLE_SM_PAIR_AUTHREQ_BOND, 16, false, denied);
        configuration(role, keyboard, full & ~BLE_SM_PAIR_AUTHREQ_SC, 16, false, denied);
        for (int level = 0; level <= 3; level++) {
            ble_hs_cfg.sm_sec_lvl = level;
            configuration(role, keyboard, full, 16, false, denied);
        }
        ble_hs_cfg.sm_sec_lvl = 4;
        ble_hs_cfg.sm_sc_only = 0;
        configuration(role, keyboard, full, 16, false, denied);
        ble_hs_cfg.sm_sc_only = 1;
        ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_DISP_YES_NO;
        configuration(role, keyboard, full, 16, false, denied);
        ble_hs_cfg.sm_io_cap = BLE_SM_IO_CAP_DISP_ONLY;
    }
    struct ble_sm_proc p = {
        .flags = BLE_SM_PROC_F_AUTHENTICATED | BLE_SM_PROC_F_SC | BLE_SM_PROC_F_BONDING,
        .pair_alg = BLE_SM_PAIR_ALG_PASSKEY, .key_size = 16
    };
    struct ble_sm_result r = {.execute = 1};
    check_result(companion_h4_accept(&p, -1, BLE_SM_IOACT_DISP, &r), &r, denied);
    r = (struct ble_sm_result){0};
    check_result(companion_h4_accept(&p, 0, BLE_SM_IOACT_STATIC, &r), &r, denied);
    p.flags &= ~BLE_SM_PROC_F_AUTHENTICATED;
    r = (struct ble_sm_result){0};
    check_result(companion_h4_accept(&p, 0, BLE_SM_IOACT_DISP, &r), &r, denied);
    printf("%d H4 decisions passed (%d allowed, %d refused)\n", total, allowed, total - allowed);
}
