#include "sogi.h"

static void SOGI_Coeff_Calc(SOGI_t* sogi);

void SOGI_Init(SOGI_t* sogi, Float_t sample_freq, Float_t grid_freq) {
    sogi->param.sample_freq = sample_freq;
    sogi->param.grid_freq   = grid_freq;

    SOGI_Coeff_Calc(sogi);
    SOGI_Reset(sogi);
}

void SOGI_Reset(SOGI_t* sogi) {
    sogi->_state.u[0]      = 0.0f;
    sogi->_state.u[1]      = 0.0f;
    sogi->_state.u[2]      = 0.0f;
    sogi->_state.osg_u[0]  = 0.0f;
    sogi->_state.osg_u[1]  = 0.0f;
    sogi->_state.osg_u[2]  = 0.0f;
    sogi->_state.osg_qu[0] = 0.0f;
    sogi->_state.osg_qu[1] = 0.0f;
    sogi->_state.osg_qu[2] = 0.0f;

    sogi->out.alpha = 0.0f;
    sogi->out.beta  = 0.0f;
}

static void SOGI_Coeff_Calc(SOGI_t* sogi) {
    Float_t wn      = sogi->param.grid_freq * 2.0f * MATH_PI;
    Float_t delta_t = 1.0f / sogi->param.sample_freq;

    Float_t x    = wn * delta_t;
    Float_t y    = x * x;
    Float_t temp = 1.0f / (x + y + 4.0f);

    sogi->_state.b0  = x * temp;
    sogi->_state.b2  = -sogi->_state.b0;
    sogi->_state.a1  = (2.0f * (4.0f - y)) * temp;
    sogi->_state.a2  = (x - y - 4.0f) * temp;
    sogi->_state.qb0 = (0.5f * y) * temp;
    sogi->_state.qb1 = sogi->_state.qb0 * 2.0f;
    sogi->_state.qb2 = sogi->_state.qb0;
}

void SOGI_Set_Sample_Frequency(SOGI_t* sogi, Float_t sample_freq) {
    sogi->param.sample_freq = sample_freq;
    SOGI_Coeff_Calc(sogi);
}

void SOGI_Set_Grid_Frequency(SOGI_t* sogi, Float_t grid_freq) {
    sogi->param.grid_freq = grid_freq;
    SOGI_Coeff_Calc(sogi);
}

void SOGI_Update(SOGI_t* sogi, Float_t sample) {
    sogi->_state.u[0] = sample;

    sogi->_state.osg_u[0] =
          sogi->_state.b0 * (sogi->_state.u[0] - sogi->_state.u[2])
        + sogi->_state.a1 * sogi->_state.osg_u[1]
        + sogi->_state.a2 * sogi->_state.osg_u[2];

    sogi->_state.osg_qu[0] =
          sogi->_state.qb0 * sogi->_state.u[0]
        + sogi->_state.qb1 * sogi->_state.u[1]
        + sogi->_state.qb2 * sogi->_state.u[2]
        + sogi->_state.a1 * sogi->_state.osg_qu[1]
        + sogi->_state.a2 * sogi->_state.osg_qu[2];

    sogi->out.alpha = sogi->_state.osg_u[0];
    sogi->out.beta  = sogi->_state.osg_qu[0];

    sogi->_state.osg_u[2]  = sogi->_state.osg_u[1];
    sogi->_state.osg_u[1]  = sogi->_state.osg_u[0];
    sogi->_state.osg_qu[2] = sogi->_state.osg_qu[1];
    sogi->_state.osg_qu[1] = sogi->_state.osg_qu[0];
    sogi->_state.u[2]      = sogi->_state.u[1];
    sogi->_state.u[1]      = sogi->_state.u[0];
}
