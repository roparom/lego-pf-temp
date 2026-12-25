#include "lego_pf_ir.h"

#include <furi.h>
#include <furi_hal_infrared.h>

typedef struct {
    const PfTransmission* transmission;
    size_t timing_index;
} PfIrTxContext;

static FuriHalInfraredTxGetDataState pf_ir_get_data_callback(
    void* context,
    uint32_t* duration,
    bool* level) {
    PfIrTxContext* tx = context;
    furi_assert(tx);
    furi_assert(duration);
    furi_assert(level);
    furi_assert(tx->timing_index < tx->transmission->timing_count);

    *level = tx->transmission->start_from_mark ^ (tx->timing_index % 2u == 0);
    *duration = tx->transmission->timings[tx->timing_index++];
    return tx->timing_index == tx->transmission->timing_count
               ? FuriHalInfraredTxGetDataStateLastDone
               : FuriHalInfraredTxGetDataStateOk;
}

bool pf_ir_send(const PfTransmission* transmission) {
    if(!transmission || transmission->timing_count == 0 ||
       transmission->timing_count > PF_TRANSMISSION_MAX_TIMINGS ||
       furi_hal_infrared_is_busy()) {
        return false;
    }

    PfIrTxContext tx = {
        .transmission = transmission,
        .timing_index = 0,
    };
    furi_hal_infrared_async_tx_set_data_isr_callback(pf_ir_get_data_callback, &tx);
    furi_hal_infrared_async_tx_start(PF_IR_CARRIER_FREQUENCY_HZ, PF_IR_DUTY_CYCLE);
    furi_hal_infrared_async_tx_wait_termination();
    furi_assert(!furi_hal_infrared_is_busy());
    return true;
}
