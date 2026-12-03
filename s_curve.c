/*
 * s_curve.c
 *
 *  Created on: 2-12-2026
 *      Author: asmnop
 */

#include "../../LIB/Inc/s_curve.h"

typedef enum
{
	S_CURVE_TRAPEZ,
	S_CURVE_TRIANGLE,
}SC_SHAPE_e;


typedef enum
{
	SEGMENT_1,
	SEGMENT_2,
	SEGMENT_3,
	SEGMENT_4,
	SEGMENT_5,
	SEGMENT_6,
	SEGMENT_7,
}SC_SEGMENT_e;

typedef struct
{
	uint8_t dir;		//	Kierunek obrotów silnika,
	uint32_t steps;		//	Ilość kroków do wykonania,
	uint32_t f_0;		//	Częstotliwości krańcowe,
	uint32_t f_max;		//	Maksymalna częstotliwość jaką może osiągnąć silnik,
	uint32_t a_max;		//	Maksymalne przyśpieszenie,
	uint32_t j_max;		//	Maksymalny zryw,

	float time[7];		//	Czas trwania poszczególnego segmentu,
	float freq[7];
	float step[7];		//	Ilość kroków wykonanych w poszczególnym segmencie,

	uint32_t f_test;	//	Testowana częstotliwość,
	uint32_t a_peak;
	uint32_t f_peak;

	float t_acc;		//	Czas trwania segmentów przyśpieszających,
	float t_dec;		//	Czas trwania segmentów zwalniających,
	float t_acc_decc;	//	Czas trwania segmentów o zmiennej częstotliwości,

	float s_acc;		//	Ilość kroków wykonanych w segmentach przyśpieszających,
	float s_dec;		//	Ilość kroków wykonanych w segmentach zwalniających,
	float s_acc_dec;	//	Ilość kroków wykonanych w segmentach o zmiennej częstotliwości,

	float f_L;
	float f_H;


}S_CURVE_t;

S_CURVE_t S;


static uint8_t S_CURVE_trapez_or_triangle(S_CURVE_t *pS)
{
	//	-sprawdzenie jaki tryb krzywej generują podane parametry ruchu,

	uint32_t L_side = (pS->f_test - pS->f_0) * pS->j_max;
	uint32_t R_side = pS->a_max * pS->a_max;

	if(L_side > R_side)
	{
		return S_CURVE_TRAPEZ;
	}

	return S_CURVE_TRIANGLE;
}

static void S_CURVE_trapez(S_CURVE_t *pS)
{
	//	-

	pS->time[0] = pS->a_max / (float)pS->j_max;
	pS->time[1] = ((pS->f_test - pS->f_0) / (float)pS->a_max) - pS->time[SEGMENT_1];
	pS->time[2] = pS->time[0];
}

static void S_CURVE_triangle(S_CURVE_t *pS)
{
	//	-

	pS->time[0] = sqrtf((pS->f_test - pS->f_0) / (float)pS->j_max);
	pS->time[1] = 0.0f;
	pS->time[2] = pS->time[0];
}

static void S_CURVE_compute_time(S_CURVE_t *pS)
{
	pS->t_acc = pS->time[0] + pS->time[1] + pS->time[2];
	pS->t_dec = pS->t_acc;
	pS->t_acc_decc = pS->t_acc + pS->t_dec;
}

static void S_CURVE_compute_steps(S_CURVE_t *pS)
{

	float a_ave = (pS->f_test - pS->f_0) / pS->t_acc;
	pS->s_acc = pS->f_0 * pS->t_acc + (a_ave * pS->t_acc * pS->t_acc) / 2;
	pS->s_dec = pS->s_acc;
	pS->s_acc_dec = pS->s_acc + pS->s_dec;
}

static void S_CURVE_compute_other_params(S_CURVE_t *pS)
{
	//	-wykonanie pozostałych obliczeń parametrów dla przyjętej wartości f_peak,

}

static uint8_t S_CURVE_get_f_peak(S_CURVE_t *pS)
{
	//	WYLICZENIA DLA PRZYŚPIESZENIA:
	if(S_CURVE_trapez_or_triangle(&S) == S_CURVE_TRAPEZ)
	{
		S_CURVE_trapez(&S);
	}
	else
	{
		S_CURVE_triangle(&S);
	}

	S_CURVE_compute_time(&S);
	S_CURVE_compute_steps(&S);

	if(S.s_acc_dec < S.steps)
	{
		S.f_peak = S.f_test;

		return 0;
	}
	else if(S.s_acc_dec == S.steps)
	{

	}
	else if(S.s_acc_dec > S.steps)
	{
		S.f_test = (S.f_L + S.f_H) / 2.0f;
		//S.f_H = S.f_test;

		return 1;
	}

	return 2;
}

static uint8_t S_CURVE_get_f_peak_2(S_CURVE_t *pS)
{
	//	WYLICZENIA DLA PRZYŚPIESZENIA:
	if(S_CURVE_trapez_or_triangle(&S) == S_CURVE_TRAPEZ)
	{
		S_CURVE_trapez(&S);
	}
	else
	{
		S_CURVE_triangle(&S);
	}

	S_CURVE_compute_time(&S);
	S_CURVE_compute_steps(&S);

	if(S.s_acc_dec < S.steps)
	{
		S.f_L = S.f_test;
		S.f_test = (S.f_L + S.f_H) / 2.0f;

		return 1;
	}
	else if(S.s_acc_dec == S.steps)
	{

	}
	else if(S.s_acc_dec > S.steps)
	{
		S.f_H = S.f_test;
		S.f_test = (S.f_L + S.f_H) / 2.0f;

		return 2;
	}

	return 3;
}

uint8_t S_CURVE_compute(const uint8_t dir, const uint32_t f, const uint32_t steps, const uint32_t f_0, const uint32_t a_max, const uint32_t j_max)
{
	//	-wyznaczenie parametrów ruchu po krzywej S,

	S.dir   = dir;
	S.f_max = f;
	S.steps = steps;
	S.f_0   = f_0;
	S.a_max = a_max;
	S.j_max = j_max;

	S.f_test = f;	//	f_max
	S.freq[SEGMENT_7] = f_0;

	S.f_L = S.f_0;
	S.f_H = S.f_max;

	//	Sprawdzenie czy zadana f_max jest możliwa do osiągnięcia,
	//	Inaczej czy liczba kroków wystarczy żeby rozpędzić silnik do wymaganej f,
	if(S_CURVE_get_f_peak(&S) == 0)
	{
		S.f_peak = S.f_test;
	}
	else
	{
		for(uint8_t i=0; i<48; i++)
		{
			S_CURVE_get_f_peak_2(&S);
		}
	}

	//	WYLICZONA OPTYMALNA CZĘSTOTLIWOŚĆ !!!:
	S.f_peak = S.f_test;


	return 0;
}



/*
static uint8_t S_CURVE_trapez_or_triangle(S_CURVE_t *pS, const S_EDGE_e eEDGE)
{
	//	-sprawdzenie jaki tryb krzywej generują podane parametry ruchu,
	//	-wybieramy również czy krzywa dotyczy przyśpieszania czy zwalniania,

	uint32_t f_edge = (eEDGE == S_ACC) ? pS->f_0 : pS->f_7;

	uint32_t L_side = (pS->f_test - f_edge) * pS->j_max;
	uint32_t R_side = pS->a_max * pS->a_max;

	if(L_side > R_side)
	{
		return S_CURVE_TRAPEZ;
	}

	return S_CURVE_TRIANGLE;
}

static void S_CURVE_trapez(S_CURVE_t *pS, const S_EDGE_e eEDGE)
{
	//	-

	uint32_t f_edge = (eEDGE == S_ACC) ? pS->f_0 : pS->f_7;

	pS->t[eEDGE] = pS->a_max / pS->j_max;
	pS->t[eEDGE + 1] = (pS->f_max - f_edge) / pS->a_max - pS->t[SEGMENT_1];
	pS->t[eEDGE + 2] = pS->t[eEDGE];

	if(eEDGE == S_ACC)
	{
		pS->t_acc = pS->t[eEDGE] + pS->t[eEDGE + 1] + pS->t[eEDGE + 2];
	}
	else if(eEDGE == S_DEC)
	{
		pS->t_dec = pS->t[eEDGE] + pS->t[eEDGE + 1] + pS->t[eEDGE + 2];
	}
}

static void S_CURVE_triangle(S_CURVE_t *pS, const S_EDGE_e eEDGE)
{
	//	-

	uint32_t f_edge = (eEDGE == S_ACC) ? pS->f_0 : pS->f_7;

	pS->t[eEDGE] = sqrtf((pS->f_test - f_edge) / (float)pS->j_max);
	pS->t[eEDGE + 1] = 0.0f;
	pS->t[eEDGE + 2] = pS->t[eEDGE];

	if(eEDGE == S_ACC)
	{
		pS->t_acc = pS->t[eEDGE] + pS->t[eEDGE + 1] + pS->t[eEDGE + 2];
	}
	else if(eEDGE == S_DEC)
	{
		pS->t_dec = pS->t[eEDGE] + pS->t[eEDGE + 1] + pS->t[eEDGE + 2];
	}
}


uint8_t S_CURVE_compute(const uint8_t dir, const uint32_t f, const uint32_t steps, const uint32_t f_0, const uint32_t f_7, const uint32_t a_max, const uint32_t j_max)
{
	//	-wyznaczenie parametrów ruchu po krzywej S,

	S.f_max = f;
	S.steps = steps;
	S.f_0 = f_0;
	S.f[SEGMENT_7] = f_7;
	S.a_max = a_max;

	S.f_test = f;

	//	WYLICZENIA DLA PRZYŚPIESZENIA:
	if(S_CURVE_trapez_or_triangle(&S, S_ACC) == S_CURVE_TRAPEZ)
	{
		S_CURVE_trapez(&S, S_ACC);
	}
	else
	{
		S_CURVE_triangle(&S, S_ACC);
	}

	//	WYLICZENIA DLA OPÓŹNIENIA:
	if(S_CURVE_trapez_or_triangle(&S, S_DEC) == S_CURVE_TRAPEZ)
	{
		S_CURVE_trapez(&S, S_DEC);
	}
	else
	{
		S_CURVE_triangle(&S, S_DEC);
	}

	//	sumujemy kroki
	//	sprawdzamy z step total


	return 0;

}











*/
