#define _CRT_SECURE_NO_WARNINGS
#include <iostream> 
#include <stdlib.h>
#include <stdio.h>
#include <windows.h>

using namespace std;

HANDLE friends[100];
HANDLE mutex;
HANDLE event;
bool** tmpBoard;
volatile int N, K, L, threads, globalResult = 0, threadPassedCounter = 0;

void init(bool** chessBoard) {
	chessBoard = new bool* [N];
	for (int i = 0; i < N; i++) {
		chessBoard[i] = new bool[N];
		for (int j = 0; j < N; j++) chessBoard[i][j] = false;
	}
}

void deinit(bool** chessBoard) {
	for (int i = 0; i < N; i++) delete[] chessBoard[i];
	delete[] chessBoard;
}

bool placabilityCheck(int i, int j, bool** chessBoard) {
	int k, l;

	if (chessBoard[i][j]) return false;

	for (k = i - 1; k >= 0; k--) if (chessBoard[k][j] == true) return false; //UP 

	for (k = i + 1; k < N; k++) if (chessBoard[k][j] == true) return false; //DOWN

	for (l = j + 1; l < N; l++) if (chessBoard[i][l] == true) return false; //RIGHT 

	for (l = j - 1; l >= 0; l--) if (chessBoard[i][l] == true) return false; //LEFT 

	for (k = i - 1, l = j + 1; k >= 0 && l < N; k--, l++) if (chessBoard[k][l] == true) return false; //UP RIGHT 

	for (k = i + 1, l = j + 1; k < N && l < N; k++, l++) if (chessBoard[k][l] == true) return false; //DOWN RIGHT 

	for (k = i + 1, l = j - 1; k < N && l >= 0; k++, l--) if (chessBoard[k][l] == true) return false; //DOWN LEFT 

	for (k = i - 1, l = j - 1; k >= 0 && l >= 0; k--, l--) if (chessBoard[k][l] == true) return false; //UP LEFT

	return true;
}

int nQueens(int index, int count, bool** localChessBoard, int idx) {
	if (count == L) {
		//for (int i = 0; i < N; i++) {
		//	for (int j = 0; j < N; j++) {
		//		if (localChessBoard[i][j] == true) printf("%c ", 'Q');
		//		else printf("%d ", false);
		//	}
		//	printf("\n");
		//}
		//printf("\n");
		return 1;
	}
	int ans = 0;

	if (threads >= N) {
		if (count == 0)
		{
			for (int j = 0; j < N; j++) {
				if (placabilityCheck(index, j, localChessBoard)) {
					localChessBoard[index][j] = true;
					ans = ans + nQueens(index + 1, count + 1, localChessBoard, idx);
					localChessBoard[index][j] = false;
				}
			}
		}
		else {
			for (int q = index; q < N; q++) {
				for (int j = 0; j < N; j++) {
					if (placabilityCheck(q, j, localChessBoard)) {
						localChessBoard[q][j] = true;
						ans = ans + nQueens(q + 1, count + 1, localChessBoard, idx);
						localChessBoard[q][j] = false;
					}
				}
			}
		}
	}
	else {
		if (idx < threads - 1)
		{
			if (count == 0)
			{
				for (int q = N / threads * idx; q < N / threads * (idx + 1); q++) {
					for (int j = 0; j < N; j++) {
						if (placabilityCheck(q, j, localChessBoard)) {
							localChessBoard[q][j] = true;
							ans = ans + nQueens(q + 1, count + 1, localChessBoard, idx);
							localChessBoard[q][j] = false;
						}
					}
				}
			}
			else {
				for (int q = index; q < N; q++) {
					for (int j = 0; j < N; j++) {
						if (placabilityCheck(q, j, localChessBoard)) {
							localChessBoard[q][j] = true;
							ans = ans + nQueens(q + 1, count + 1, localChessBoard, idx);
							localChessBoard[q][j] = false;
						}
					}
				}
			}

		}
		else
		{
			if (count == 0)
			{
				for (int q = N / threads * idx; q < N; q++) {
					for (int j = 0; j < N; j++) {
						if (placabilityCheck(q, j, localChessBoard)) {
							localChessBoard[q][j] = true;
							ans = ans + nQueens(q + 1, count + 1, localChessBoard, idx);
							localChessBoard[q][j] = false;
						}
					}
				}
			}
			else {
				for (int q = index; q < N; q++) {
					for (int j = 0; j < N; j++) {
						if (placabilityCheck(q, j, localChessBoard)) {
							localChessBoard[q][j] = true;
							ans = ans + nQueens(q + 1, count + 1, localChessBoard, idx);
							localChessBoard[q][j] = false;
						}
					}
				}
			}

		}
	}
	return ans;
}

DWORD WINAPI thread_entry(void* param) {
	volatile int idx = (char*)param - (char*)0, result;

	if (idx >= N){
		WaitForSingleObject(mutex, INFINITE);
		if (++threadPassedCounter == threads) SetEvent(event);
		ReleaseMutex(mutex);
		return 0;
	}

	bool** chessBoard = tmpBoard;
	chessBoard = new bool* [N];
	for (int i = 0; i < N; i++) {
		chessBoard[i] = new bool[N];
		for (int j = 0; j < N; j++) chessBoard[i][j] = tmpBoard[i][j];
	}

	result = nQueens(idx, 0, chessBoard, idx);

	WaitForSingleObject(mutex, INFINITE);
	globalResult += result;
	if (++threadPassedCounter == threads) SetEvent(event);
	ReleaseMutex(mutex);
	deinit(chessBoard);

	return 0;
}

int main() {
	FILE* f = fopen("input.txt", "r");
	FILE* oFile = fopen("output.txt", "w");
	FILE* tFile = fopen("time.txt", "w");

	mutex = CreateMutex(NULL, FALSE, NULL);
	event = CreateEvent(NULL, FALSE, FALSE, NULL);

	int result = 0;
	fscanf(f, "%d%d%d%d", &threads, &N, &L, &K);
	tmpBoard = new bool* [N];
	for (int i = 0; i < N; i++) {
		tmpBoard[i] = new bool[N];
		for (int j = 0; j < N; j++) tmpBoard[i][j] = false;
	}
	for (int i = 0; i < K; i++) {
		volatile int x, y;
		fscanf(f, "%d%d", &x, &y);
		tmpBoard[x][y] = true;
	}
	for (int q = 0; q < threads; q++)
		friends[q] = CreateThread(0, 0, thread_entry, (void*)((char*)+q), 0, 0);

	DWORD begin = GetTickCount();
	//result = nQueens(0, 0);
	WaitForSingleObject(event, INFINITE);
	DWORD time = GetTickCount() - begin;

	fprintf(oFile, "%d", globalResult);
	fprintf(tFile, "%d", time);

	fclose(f);
	fclose(oFile);
	fclose(tFile);
	return 0;
}