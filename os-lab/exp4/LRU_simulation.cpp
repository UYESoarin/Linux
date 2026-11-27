#include <iostream>
#include <vector>
#include <list>
#include <algorithm>

using namespace std;

// 1. 页表项 
struct Page{
	int pNo;	// 页号 
	int bNo;	// 块号 
	int P;		// 中断位 (0:不在内存；1:在内存) 
	int A;		// 访问位 
};

// 2. 进程控制块 
struct PCB{
	Page* pHead; 	// 页表头指针 
	int pCount;		// 页表限长 
};

//  3. 全局变量 
int pSize;				// 页大小 
int bCount;				// 总物理块数 
vector<int> bmp;		// 位示图 
list<Page*> pageQueue;	// LRU页队列（队头为最近使用，队尾为最久未使用） 

// 4. 函数声明
void SysInit();
PCB* NewProc();
void Access(PCB* p);
int Relocate(PCB*, int);
void LackPage(Page*);
void NonLackPage(Page*);

// 5. 核心实现 
void SysInit(){
	cout << "=== System Initialization ===" << endl;
	cout << "Please enter page size (Bytes): ";
	cin >> pSize;
	cout << "Please enter physical block count: ";
	cin >> bCount;
	
	// 初始化位示图 
	bmp.assign(bCount, 0);
	cout << "[SysInit] Success. Bitmap created. Free blocks: " << bCount << "\n" << endl;
}

PCB* NewProc(){
	int procSize;
	cout << "=== Process Creation ===" << endl;
	cout << "Please enter process size (Bytes): ";
	cin >> procSize;
	
	PCB* p = new PCB;
	p->pCount = (procSize + pSize - 1) / pSize; // 向上取整 
	p->pHead = new Page[p->pCount];
	
	for (int i = 0; i < p->pCount; ++i) {
		p->pHead[i].pNo = i;
		p->pHead[i].bNo = -1; // 初始无物理块
		p->pHead[i].P = 0;    // 初始都不在内存 
		p->pHead[i].A = 0;
	}
	cout << "[NewProc] Success. Total pages required: " << p->pCount << "\n" << endl;
	return p;
}

void Access(PCB* p) {
	int logAddr;
	cout << "=== Memory Access Simulation ===" << endl;
	while (true) {
		cout << "\nPlease enter logical address (-1 to exit): ";
		cin >> logAddr;
		if (logAddr == -1) break;
		
		int phyAddr = Relocate(p, logAddr);
		if (phyAddr < 0) {
			cout << "[Error] Access Denied: Address out of range!" << endl;
		} else {
			cout << "[Success] Physical Address: " << phyAddr << endl;
		}
	}
}

int Relocate(PCB* p, int logAddr) {
	int pNo = logAddr / pSize;
	int offset = logAddr % pSize;
	
	// 越界判断
	if (pNo >= p->pCount || pNo < 0) return -1;
	
	Page* page = &(p->pHead[pNo]);
	if (page->P == 0) {
		LackPage(page);
	} else {
		NonLackPage(page);
	}
	
	return page->bNo * pSize + offset;
}

// 页面命中： 将页移到队头
void NonLackPage(Page* page) {
	page->A = 1; // 访问位置 1 
	// 队列中找到该页并移动到队头 
	for (auto it = pageQueue.begin(); it != pageQueue.end(); ++it) {
		if (*it == page) {
			// splice 将节点剪切到链表头部，时间复杂度 O(1) 
			pageQueue.splice(pageQueue.begin(), pageQueue, it);
			break;
		}
	}
	cout << "[Page Hit] Page " << page->pNo << " found in memory. Moved to LRU queue head." << endl;
}

// 页面缺失：分配物理块，或淘汰队尾 
void LackPage(Page* page) {
	int freeBlock = -1;
	// 寻找空闲物理块 
	for (int i = 0; i < bCount; ++i) {
		if (bmp[i] == 0) {
			freeBlock = i;
			break;
		}
	}
	
	// 如果没有空闲块，进行 LRU 淘汰
	if (freeBlock == -1) {
		Page* victim = pageQueue.back(); // 取队尾（最久未使用） 
		pageQueue.pop_back();
		
		freeBlock = victim->bNo; // 回收物理块 
		victim->P = 0;           // 换出内存
		
		cout << "[Page Fault] Memory full! LRU Evicted Page " << victim->pNo 
		     << " (reclaimed physical block " << freeBlock << ")" << endl;
	} else {
		cout << "[Page Fault] Allocated free physical block " << freeBlock 
		     << " to Page " << page->pNo << endl;
	}
	
	// 装入新页
	page->bNo = freeBlock;
	page->P = 1;
	page->A = 1;
	bmp[freeBlock] = 1; // 位示图更新 
	
	// 插入队头
	pageQueue.push_front(page);
}

int main() {
	cout << "--- Request Paging Memory Management Simulator (LRU) ---" << endl;
	
	SysInit();
	PCB* p = NewProc();
	Access(p);
	
	// 清理资源
	delete[] p->pHead;
	delete p;
	
	cout << "\n[System] Simulation ended. Resources cleaned up." << endl;
	return 0;
}
