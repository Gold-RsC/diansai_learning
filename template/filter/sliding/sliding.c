#include "sliding.h"

#define SLIDING_FILTER_INV_WINDOW_SIZE (1.0f / (Float_t)SLIDING_FILTER_WINDOW_SIZE)

void Sliding_Filter_Init(Sliding_Filter_t* filter, Float_t out_min, Float_t out_max, Float_t initial_value) {
    filter->param.out_min = out_min;
    filter->param.out_max = out_max;
    filter->out           = initial_value;

    for (size_t i = 0; i < SLIDING_FILTER_WINDOW_SIZE; ++i) {
        filter->_state.window[i] = initial_value;
    }
    filter->_state.sum = initial_value * (Float_t)SLIDING_FILTER_WINDOW_SIZE;
    filter->_state.idx = 0;
}

Float_t Sliding_Filter_Update(Sliding_Filter_t* filter, Float_t measurement) {
    filter->_state.sum += measurement - filter->_state.window[filter->_state.idx];
    filter->_state.window[filter->_state.idx] = measurement;

    filter->_state.idx++;
    if (filter->_state.idx >= SLIDING_FILTER_WINDOW_SIZE) {
        filter->_state.idx = 0;
    }

    Float_t average = filter->_state.sum * SLIDING_FILTER_INV_WINDOW_SIZE;
    filter->out = clamp(average, filter->param.out_min, filter->param.out_max);

    return filter->out;
}
