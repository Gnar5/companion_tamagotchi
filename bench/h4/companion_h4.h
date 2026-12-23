/* Development probe only. Called under the NimBLE host lock, after method
 * selection and before either role may advance a new pairing procedure.
 * Existing-bond encryption uses a separate path. Keep this symbol in the ELF
 * so the isolated link can be checked independently of the sketch banner. */
static __attribute__((noinline)) bool
companion_h4_accept(const struct ble_sm_proc *proc, int selection_rc,
                    uint8_t action, struct ble_sm_result *res)
{
    const uint8_t required = BLE_SM_PROC_F_AUTHENTICATED |
                             BLE_SM_PROC_F_SC | BLE_SM_PROC_F_BONDING;

    if (selection_rc != 0 ||
        ble_hs_cfg.sm_sec_lvl != 4 || !ble_hs_cfg.sm_sc_only ||
        ble_hs_cfg.sm_io_cap != BLE_SM_IO_CAP_DISP_ONLY ||
        (proc->flags & required) != required ||
        proc->pair_alg != BLE_SM_PAIR_ALG_PASSKEY ||
        action != BLE_SM_IOACT_DISP) {
        res->sm_err = BLE_SM_ERR_AUTHREQ;
    } else if (proc->key_size != BLE_SM_PAIR_KEY_SZ_MAX) {
        res->sm_err = BLE_SM_ERR_ENC_KEY_SZ;
    } else {
        return true;
    }

    res->execute = 0;
    res->app_status = BLE_HS_SM_US_ERR(res->sm_err);
    res->enc_cb = 1;
    res->keep_bond = 1;
    res->terminate = 1;
    return false;
}
