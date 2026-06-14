#include "stdafx.h"

#define	WIDTH			72						// size of the cards
#define	HEIGHT			96
#define XOVERLAP		16
#define YOVERLAP		48
#define	CONTRACT_STRING	34


CARD	deck[52];								// deck of shuffled cards
HAND	hands[4];								// hands from N, E, S, W
int		hcPoints[4];							// points for each hand
int		totalPoints[4];
int		deal;									// which deal is this
int		dealer;									// who is the dealer (N, E, S, W)
int		vulnerable;								// index into vulnerable table
char 	contract1List[CONTRACT_STRING];			// list of contracts that can be made
char 	contract2List[CONTRACT_STRING];
char 	parList[CONTRACT_STRING];				// par score string
ddTableDealsPBN DDdealsPBN;						// PBN format for our deal
ddTablesRes tableRes;							// dummy dummy results
allParResults pres;								// par results


static VULNERABLE Vulnerable[16] = 
{ 
	VUL_NONE, VUL_NS, VUL_EW, VUL_BOTH,
	VUL_NS, VUL_EW, VUL_BOTH, VUL_NONE,
	VUL_EW, VUL_BOTH, VUL_NONE, VUL_NS,
	VUL_BOTH, VUL_NONE, VUL_NS, VUL_EW,
};
static char * DealerString[4] = { "N Deals", "E Deals", "S Deals", "W Deals" };
static char * VulString[4] = { "None Vul", "N-S Vul", "E-W Vul", "Both Vul" };
static char * SpotChar = "23456789TJQKA";
static char * DealerChar = "NESW";
static char * ContractString[CONTRACTS] = { "C", "D", "H", "S", "NT" };
// mode = 0: par calculation, vulnerability None
// mode = 1: par calculation, vulnerability All
// mode = 2: par calculation, vulnerability NS
// mode = 3: par calculation, vulnerability EW
static int	  Mode[4] = { 0, 2, 3, 1 };


void GameInit()
{
	deal = 0;
	dealer = -1;
	vulnerable = -1;
}

struct Contract
{
	int8	tricks;			// 7 to 13
	int8	contract;		// see CONTRACTS enum 0=clubs...4=no trump
	int8	resIndex;		// 0=spades, ... 3=clubs, 4=notrump
};
static Contract contracts[35] = 
{
	{ 13, CONTRACT_NOTRUMP, 4 },
	{ 13, CONTRACT_SPADES, 0 },
	{ 13, CONTRACT_HEARTS, 1 },
	{ 13, CONTRACT_DIAMONDS, 2 },
	{ 13, CONTRACT_CLUBS, 3 },
	{ 12, CONTRACT_NOTRUMP, 4 },
	{ 12, CONTRACT_SPADES, 0 },
	{ 12, CONTRACT_HEARTS, 1 },
	{ 12, CONTRACT_DIAMONDS, 2 },
	{ 12, CONTRACT_CLUBS, 3 },
	{ 11, CONTRACT_NOTRUMP, 4 },	// 460
	{ 11, CONTRACT_SPADES, 0 },	// 450
	{ 11, CONTRACT_HEARTS, 1 },
	{ 10, CONTRACT_NOTRUMP, 4 },	// 430
	{ 10, CONTRACT_SPADES, 0 },	// 420
	{ 10, CONTRACT_HEARTS, 1 },
	{ 11, CONTRACT_DIAMONDS, 2 },	// 400
	{ 11, CONTRACT_CLUBS, 3 },
	{ 9, CONTRACT_NOTRUMP, 4 },	// 400	
	{ 9, CONTRACT_SPADES, 0 },		// 140
	{ 9, CONTRACT_HEARTS, 1 },
	{ 10, CONTRACT_DIAMONDS, 2 },	// 130
	{ 10, CONTRACT_CLUBS, 3 },
	{ 8, CONTRACT_NOTRUMP, 4 },	// 120
	{ 9, CONTRACT_DIAMONDS, 2 },	// 110
	{ 9, CONTRACT_CLUBS, 3 },
	{ 8, CONTRACT_SPADES, 0 },		// 110
	{ 8, CONTRACT_HEARTS, 1 },
	{ 8, CONTRACT_DIAMONDS, 2 },	// 90
	{ 8, CONTRACT_CLUBS, 3 },
	{ 7, CONTRACT_NOTRUMP, 4 },	// 90
	{ 7, CONTRACT_SPADES, 0 },		// 80
	{ 7, CONTRACT_HEARTS, 1 },
	{ 7, CONTRACT_DIAMONDS, 2 },	// 70
	{ 7, CONTRACT_CLUBS, 3 },
};

void ListContracts()
{
	char string[20], dir1, dir2, who[20], suit;
	int index, contract;
	char * list;

	// change format from the dll call to include a + for positive scores 
	// and how many down for sacrifices
	parList[0] = 0;
	for (int i = 2; i < (int)strlen(pres.presults[0].parScore[0]); i++)
	{
		if (pres.presults[0].parScore[0][i] == '-')
		{
			strncpy(parList, &pres.presults[0].parScore[0][i], 10);
			break;
		}
		else if (pres.presults[0].parScore[0][i] >= '1'
		&&	pres.presults[0].parScore[0][i] <= '9')
		{
			parList[0] = '+';
			strncpy(&parList[1], &pres.presults[0].parScore[0][i], 10);
			break;
		}
	}
	index = strlen(pres.presults[0].parContractsString[0]);
	if (pres.presults[0].parContractsString[0][index-1] == 'x')	// this is a sacrifice
	{
		int cnt = sscanf(pres.presults[0].parContractsString[0], "%c%c:%s %d%c", &dir1, &dir2, who, &contract, &suit);
		if (suit == 'S')
			index = 0;
		else if (suit == 'H')
			index = 1;
		else if (suit == 'D')
			index = 2;
		else if (suit == 'C')
			index = 3;
		else 
			index = 4;
		int down;
		if (who[0] == 'N')
			down = 6 + contract - tableRes.results[0].resTable[index][0];
		else if (who[0] == 'S')
			down = 6 + contract - tableRes.results[0].resTable[index][2];
		else if (who[0] == 'E')
			down = 6 + contract - tableRes.results[0].resTable[index][1];
		else
			down = 6 + contract - tableRes.results[0].resTable[index][3];
		sprintf(parList, "%s:%s %d%cx-%d", parList, who, contract, suit, down);
	}
	contract1List[0] = 0;
	contract2List[0] = 0;
	list = contract1List;
	for (int i = 0; i < 35; i++)
	{
		index = contracts[i].resIndex;
		// NS contracts
		if (tableRes.results[0].resTable[index][0] == contracts[i].tricks
		&&	tableRes.results[0].resTable[index][2] == contracts[i].tricks)
		{
			sprintf(string, "NS %d%s; ", contracts[i].tricks - 6, ContractString[contracts[i].contract]);
			if (strlen(string) + strlen(list) >= CONTRACT_STRING)
				list = contract2List;
			strncat(list, string, CONTRACT_STRING);
		}
		else if (tableRes.results[0].resTable[index][0] == contracts[i].tricks)
		{
			sprintf(string, "N %d%s; ", contracts[i].tricks - 6, ContractString[contracts[i].contract]);
			if (strlen(string) + strlen(list) >= CONTRACT_STRING)
				list = contract2List;
			strncat(list, string, CONTRACT_STRING);
		}
		else if (tableRes.results[0].resTable[index][2] == contracts[i].tricks)
		{
			sprintf(string, "S %d%s; ", contracts[i].tricks - 6, ContractString[contracts[i].contract]);
			if (strlen(string) + strlen(list) >= CONTRACT_STRING)
				list = contract2List;
			strncat(list, string, CONTRACT_STRING);
		}
		// EW contracts
		if (tableRes.results[0].resTable[index][1] == contracts[i].tricks
		&&	tableRes.results[0].resTable[index][3] == contracts[i].tricks)
		{
			sprintf(string, "EW %d%s; ", contracts[i].tricks - 6, ContractString[contracts[i].contract]);
			if (strlen(string) + strlen(list) >= CONTRACT_STRING)
				list = contract2List;
			strncat(list, string, CONTRACT_STRING);
		}
		else if (tableRes.results[0].resTable[index][1] == contracts[i].tricks)
		{
			sprintf(string, "E %d%s; ", contracts[i].tricks - 6, ContractString[contracts[i].contract]);
			if (strlen(string) + strlen(list) >= CONTRACT_STRING)
				list = contract2List;
			strncat(list, string, CONTRACT_STRING);
		}
		else if (tableRes.results[0].resTable[index][3] == contracts[i].tricks)
		{
			sprintf(string, "W %d%s; ", contracts[i].tricks - 6, ContractString[contracts[i].contract]);
			if (strlen(string) + strlen(list) >= CONTRACT_STRING)
				list = contract2List;
			strncat(list, string, CONTRACT_STRING);
		}
	}
}


void Shuffle(void)
{
	for (int spot = 0; spot < SPOTS; spot++)
	{
		deck[spot].spot = spot;
		deck[spot].suit = SUIT_SPADES;
		deck[spot+SPOTS].spot = spot;
		deck[spot+SPOTS].suit = SUIT_HEARTS;
		deck[spot+SPOTS*2].spot = spot;
		deck[spot + SPOTS * 2].suit = SUIT_CLUBS;
		deck[spot + SPOTS * 3].spot = spot;
		deck[spot + SPOTS * 3].suit = SUIT_DIAMONDS;
	}
#if 1	// used to put 13 cards in each hand to size the window
	CARD c;
	for (int i = 0; i < 52; i++)
	{
		int r = Random(52);
		c = deck[r];
		deck[r] = deck[i];
		deck[i] = c;
	}
#endif
}


int	CompareSpots(const void * e1, const void * e2)
{
	int8 spot1 = *((int8 *)e1);
	int8 spot2 = *((int8 *)e2);
	if (spot1 < spot2)							// sort by largest first
		return 1;
	return -1;
}


//
//	Total points add distribution
//	Unsupported honors total points
//	A - 6 points (no deduction)
//	K - 3 points (-2 deduction)
//	Q - 2 points (-2 deduction)
//	J - 2 points (-1 deduction)
//	AK - 8 points (no deduction)
//	AQ - 6 points (-1 deduction)
//	AJ - 5 points (-1 deduction)
//	KQ - 5 points (-1 deduction)
//	KJ - 3 points (-2 deduction)
//	QJ - 2 points (-2 deduction)
//	Ax - 5 points (no deduction)
//	Kx - 3 points (-1 deduction)
//	Qx - 2 points (-1 deduction)
//	Jx - 1 point (-1 deduction)
//
void NewDeal(bool redeal)
{
	static int	unsupportedHonorSingletonDeduction[4] = { -1, -2, -2, 0 };
	static int	unsupportedAceHonorDeduction[3] = { -1, -1, 0 };
	static int	unsupportedKingHonorDeduction[2] = { -2, -1 };
	static int	unsupportedQueenHonorDeduction = -2;
	static int	unsupportedHonorDeduction = -1;
	int h;

	Shuffle();
	if (redeal == false)
	{
		deal++;
		if (++dealer > 3)
			dealer = 0;
		if (++vulnerable > 15)
			vulnerable = 0;
	}
	// place cards into each hand and sort the suits
	hands[0].suits[0].count = hands[0].suits[1].count = hands[0].suits[2].count = hands[0].suits[3].count = 0;
	hands[1].suits[0].count = hands[1].suits[1].count = hands[1].suits[2].count = hands[1].suits[3].count = 0;
	hands[2].suits[0].count = hands[2].suits[1].count = hands[2].suits[2].count = hands[2].suits[3].count = 0;
	hands[3].suits[0].count = hands[3].suits[1].count = hands[3].suits[2].count = hands[3].suits[3].count = 0;
	int n = 0;
	for (h = 0; h < 4; h++)
	{
		for (int c = 0; c < 13; c++, n++)
		{
			int suit = deck[n].suit;
			int count = hands[h].suits[suit].count;
			hands[h].suits[suit].spots[count] = deck[n].spot;
			hands[h].suits[suit].count++;
		}
		for (int s = 0; s < 4; s++)
		{
			qsort(hands[h].suits[s].spots, hands[h].suits[s].count, sizeof(hands[h].suits[s].spots[0]), CompareSpots);
		}
	}
	// count points
	hcPoints[0] = hcPoints[1] = hcPoints[2] = hcPoints[3] = 0;
	totalPoints[0] = totalPoints[1] = totalPoints[2] = totalPoints[3] = 0;
	for (h = 0; h < 4; h++)
	{
		for (int s = 0; s < 4; s++)
		{
			for (int c = 0; c < hands[h].suits[s].count; c++, n++)
			{
				if (hands[h].suits[s].spots[c] <= SPOT_TEN)
					break;
				hcPoints[h] += hands[h].suits[s].spots[c] - SPOT_TEN;
				totalPoints[h] += hands[h].suits[s].spots[c] - SPOT_TEN;
			}
			if (hands[h].suits[s].count < 3)
			{
				totalPoints[h] += 3 - hands[h].suits[s].count;			// distribution points
				// unsupported honors adjustment
				if (hands[h].suits[s].count == 1
				&&  hands[h].suits[s].spots[0] >= SPOT_JACK)			// stiff JQKA
					totalPoints[h] += unsupportedHonorSingletonDeduction[hands[h].suits[s].spots[0] - SPOT_JACK];
				else if (hands[h].suits[s].count == 2
				&&	hands[h].suits[s].spots[0] == SPOT_ACE
				&&  hands[h].suits[s].spots[1] >= SPOT_JACK)
					totalPoints[h] += unsupportedAceHonorDeduction[hands[h].suits[s].spots[1] - SPOT_JACK];
				else if (hands[h].suits[s].count == 2
				&& hands[h].suits[s].spots[0] == SPOT_KING
				&&  hands[h].suits[s].spots[1] >= SPOT_JACK)
					totalPoints[h] += unsupportedKingHonorDeduction[hands[h].suits[s].spots[1] - SPOT_JACK];
				else if (hands[h].suits[s].count == 2
				&& hands[h].suits[s].spots[0] == SPOT_QUEEN
				&&  hands[h].suits[s].spots[1] >= SPOT_JACK)
					totalPoints[h] += unsupportedQueenHonorDeduction;
				else if (hands[h].suits[s].spots[0] >= SPOT_JACK
				&& hands[h].suits[s].spots[0] != SPOT_ACE)
					totalPoints[h] += unsupportedHonorDeduction;
			}
		}
	}
	// create PBN format
	DDdealsPBN.noOfTables = 1;
	n = 0;
	DDdealsPBN.deals[0].cards[n++] = DealerChar[dealer];
	DDdealsPBN.deals[0].cards[n++] = ':';
	h = dealer;
	do
	{
		for (int s = 0; s < 4; s++)
		{
			for (int c = 0; c < hands[h].suits[s].count; c++)
			{
				DDdealsPBN.deals[0].cards[n++] = SpotChar[hands[h].suits[s].spots[c]];
			}
			if (s == 3)
				DDdealsPBN.deals[0].cards[n++] = ' ';
			else
				DDdealsPBN.deals[0].cards[n++] = '.'; 
		}
		if (++h > 3)
			h = 0;
	} while (h != dealer);
	n--;																// remove last space
	DDdealsPBN.deals[0].cards[n] = 0;
	int mode = Mode[Vulnerable[vulnerable]];							// par calculation based on vulnerability
	int trumpFilter[DDS_STRAINS] = { 0, 0, 0, 0, 0 };					// All contracts
	int res;
	res = CalcAllTablesPBN(&DDdealsPBN, mode, trumpFilter, &tableRes, &pres);
	if (res != RETURN_NO_FAULT)
	{
	// ?? add dialog
	}
	ListContracts();													// list of contracts that can be made
}


int xStart[4] = { 268, 484, 268, 4, };									// N, E, S, W
int yStart[4] = { 4, 248, 500, 248, };
static	RECT DealRect =			{ 650, 4, 740, 60 };
static	RECT DealerRect =		{ 4, 4, 100, 20 };
static	RECT VulnerableRect =	{ 4, 24, 100, 40 };
static	RECT ContractRect =		{ 4, 44, 100, 60 };
static	RECT NorthPointRect =	{ 24, 84, 40, 100 };
static	RECT EastPointRect =	{ 44, 104, 60, 120 };
static	RECT SouthPointRect =	{ 24, 124, 40, 140 };
static	RECT WestPointRect =	{ 4, 104, 20, 120 };
static	RECT NorthTPointRect =	{ 124, 84, 140, 100 };
static	RECT EastTPointRect =	{ 144, 104, 160, 120 };
static	RECT SouthTPointRect =	{ 124, 124, 140, 140 };
static	RECT WestTPointRect =	{ 104, 104, 120, 120 };
static	RECT HeaderTrickRect =	{ 10, 504, 120, 520 };
static	RECT NoTrumpTrickRect = { 10, 524, 120, 540 };
static	RECT SpadeTrickRect =	{ 10, 544, 120, 560 };
static	RECT HeartTrickRect =	{ 10, 564, 120, 580 };
static	RECT DiamondTrickRect = { 10, 584, 120, 600 };
static	RECT ClubTrickRect =	{ 10, 604, 120, 620 };
static	RECT Contract1Rect =	{ 10, 644, 260, 660 };
static	RECT Contract2Rect =	{ 10, 664, 260, 680 };
static	RECT ParRect =			{ 10, 704, 260, 720 };

void DrawCards(HWND hWnd, HDC hdc, PAINTSTRUCT ps)
{
	HDC hdcMem = CreateCompatibleDC(hdc);
	HBITMAP hbmOld = (HBITMAP)SelectObject(hdcMem, hCards);				// select new object and save the old

	// draw each hand
	for (int h = 0; h < 4; h++)
	{
		for (int s = 0; s < 4; s++)
		{
			for (int c = 0; c < hands[h].suits[s].count; c++)
			{
				BitBlt(hdc, xStart[h] + c * XOVERLAP, yStart[h] + s * YOVERLAP, WIDTH, HEIGHT, hdcMem, hands[h].suits[s].spots[c] * WIDTH, s * HEIGHT, SRCCOPY);
			}
		}
	}
	char string[120];
	HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
	LOGFONT logfont;
	GetObject(hFont, sizeof(LOGFONT), &logfont);
	logfont.lfHeight = 48;
	logfont.lfWeight = 1000;		// 400=normal 700=bold 1000=max
	HFONT hNewFont = CreateFontIndirect(&logfont);
	HFONT hOldFont = (HFONT)SelectObject(hdc, hNewFont);
	sprintf(string, "%d", deal);
	DrawText(hdc, string, -1, &DealRect, DT_RIGHT | DT_TOP);
	SelectObject(hdc, hOldFont);										// reset font

	DrawText(hdc, DealerString[dealer], -1, &DealerRect, DT_LEFT | DT_TOP);
	DrawText(hdc, VulString[Vulnerable[vulnerable]], -1, &VulnerableRect, DT_LEFT | DT_TOP);

	sprintf(string, "%d", hcPoints[0]);
	DrawText(hdc, string, -1, &NorthPointRect, DT_CENTER | DT_TOP);
	sprintf(string, "%d", hcPoints[1]);
	DrawText(hdc, string, -1, &EastPointRect, DT_CENTER | DT_TOP);
	sprintf(string, "%d", hcPoints[2]);
	DrawText(hdc, string, -1, &SouthPointRect, DT_CENTER | DT_TOP);
	sprintf(string, "%d", hcPoints[3]);
	DrawText(hdc, string, -1, &WestPointRect, DT_CENTER | DT_TOP);

	sprintf(string, "%d", totalPoints[0]);
	DrawText(hdc, string, -1, &NorthTPointRect, DT_CENTER | DT_TOP);
	sprintf(string, "%d", totalPoints[1]);
	DrawText(hdc, string, -1, &EastTPointRect, DT_CENTER | DT_TOP);
	sprintf(string, "%d", totalPoints[2]);
	DrawText(hdc, string, -1, &SouthTPointRect, DT_CENTER | DT_TOP);
	sprintf(string, "%d", totalPoints[3]);
	DrawText(hdc, string, -1, &WestTPointRect, DT_CENTER | DT_TOP);

	DrawText(hdc, "     N  S  E  W", -1, &HeaderTrickRect, DT_LEFT | DT_TOP);
	sprintf(string, "NT: %2d %2d  %2d %2d",
		tableRes.results[0].resTable[4][0], tableRes.results[0].resTable[4][2],
		tableRes.results[0].resTable[4][1], tableRes.results[0].resTable[4][3]);
	DrawText(hdc, string, -1, &NoTrumpTrickRect, DT_LEFT | DT_TOP);
	sprintf(string, "  S: %2d %2d  %2d %2d",
		tableRes.results[0].resTable[0][0], tableRes.results[0].resTable[0][2],
		tableRes.results[0].resTable[0][1], tableRes.results[0].resTable[0][3]);
	DrawText(hdc, string, -1, &SpadeTrickRect, DT_LEFT | DT_TOP);
	sprintf(string, "  H: %2d %2d  %2d %2d",
		tableRes.results[0].resTable[1][0], tableRes.results[0].resTable[1][2],
		tableRes.results[0].resTable[1][1], tableRes.results[0].resTable[1][3]);
	DrawText(hdc, string, -1, &HeartTrickRect, DT_LEFT | DT_TOP);
	sprintf(string, "  D: %2d %2d  %2d %2d",
		tableRes.results[0].resTable[2][0], tableRes.results[0].resTable[2][2],
		tableRes.results[0].resTable[2][1], tableRes.results[0].resTable[2][3]);
	DrawText(hdc, string, -1, &DiamondTrickRect, DT_LEFT | DT_TOP);
	sprintf(string, "  C: %2d %2d  %2d %2d",
		tableRes.results[0].resTable[3][0], tableRes.results[0].resTable[3][2],
		tableRes.results[0].resTable[3][1], tableRes.results[0].resTable[3][3]);
	DrawText(hdc, string, -1, &ClubTrickRect, DT_LEFT | DT_TOP);

	DrawText(hdc, contract1List, -1, &Contract1Rect, DT_LEFT | DT_TOP);
	DrawText(hdc, contract2List, -1, &Contract2Rect, DT_LEFT | DT_TOP);

//	sprintf(string, "Par %s %s", &pres.presults[0].parContractsString[0][3], &pres.presults[0].parScore[0][3]);
	sprintf(string, "Par %s", parList);
	DrawText(hdc, string, -1, &ParRect, DT_LEFT | DT_TOP);

	// restore defaults
	SelectObject(hdcMem, hbmOld);										// restore the old object
	DeleteDC(hdcMem);													// delete 												
	DeleteObject(hNewFont);	
}
