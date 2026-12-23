#include <string.h>
/* Only the host-side fields used by the selected vendor functions.
 * The controller, callbacks and storage below are test doubles. */
#define MYNEWT_VAL(x) 0
#define BLE_HS_DBG_ASSERT(x) assert(x)
#define BLE_HS_LOG(...) ((void)0)
#define BLE_HS_EINVAL 3
#define BLE_HS_SM_US_ERR(x) (0x400 + (x))
#define min(a,b) ((a) < (b) ? (a) : (b))
struct ble_sm_proc {
    uint8_t state, flags, pair_alg, key_size, rx_key_flags;
    uint8_t pair_req[1 + sizeof(struct ble_sm_pair_cmd)];
    uint8_t pair_rsp[1 + sizeof(struct ble_sm_pair_cmd)];
};
struct ble_sm_result {
    struct { int action; } passkey_params;
    int state_arg, out_of_order, restore, bonded;
    int sm_err, app_status, execute, enc_cb, keep_bond, terminate;
};
static struct {
    uint8_t sm_sec_lvl, sm_sc_only, sm_io_cap;
} ble_hs_cfg = {4, 1, BLE_SM_IO_CAP_DISP_ONLY};

/* Legacy is outside the profile. Even a successful selector cannot admit it. */
static int ble_sm_lgcy_io_action(struct ble_sm_proc *proc, uint8_t *action)
{
    proc->pair_alg = BLE_SM_PAIR_ALG_PASSKEY;
    proc->flags |= BLE_SM_PROC_F_AUTHENTICATED;
    *action = BLE_SM_IOACT_DISP;
    return 0;
}

/* Observe the real result dispatcher's decisions in a single-threaded model. */
#define BLE_SM_PROC_STATE_NONE 255
#define BLE_HS_ENOTCONN 7
#define BLE_ERR_AUTH_FAIL 5
static struct observed {
    int failure, terminated, removed, freed, reported, advanced, stored, passkey;
} events;
static struct ble_sm_proc active = {.flags = BLE_SM_PROC_F_BONDING};
#define ble_hs_lock() ((void)0)
#define ble_hs_unlock() ((void)0)
#define ble_sm_proc_find(h, state, role, prev) (*(prev) = NULL, &active)
#define ble_sm_exec(...) (events.advanced++)
#define ble_sm_proc_remove(p, prev) ((void)(prev), events.removed++)
#define ble_sm_proc_set_timer(...) (events.advanced++)
#define ble_sm_pair_fail_tx(h, err) ((void)(h), events.failure = (err))
#define ble_gap_terminate(...) (events.terminated++)
#define ble_sm_maybe_remove_bond_on_fail(h, r) assert((r)->keep_bond)
#define ble_gap_pairing_complete_event(h, err) assert((err) != 0)
#define ble_sm_persist_keys(...) (events.stored++)
#define ble_gap_enc_event(h, status, ...) (assert((status) != 0), events.reported++)
#define ble_gap_passkey_event(...) (events.passkey++)
#define ble_sm_proc_free(...) (events.freed++)
