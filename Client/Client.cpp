// 客户端

#include <stdio.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")
#define RECV_BUFFER_LEN 1024 * 1024 * 1  

// 将这个结构体按1字节对齐
#pragma pack(push, 1)
struct PacketHeader {
	int magic;// 4字节包头
	int cmd;// 4字节命令号
	int body_len;// 数据长度
};
#pragma pack(pop)

struct Packet
{
	PacketHeader header;// 包头
	char body[];// 包数据
};

Packet* PackPacket(int cmd, char* buffer, int buffer_len);
Packet* ParsePacket(char* buffer, int len);
int InitSocket();
SOCKET g_client_socket;
SOCKADDR_IN g_server_addr;

LRESULT CALLBACK winProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
	switch (msg)
	{
	default:
		return DefWindowProc(hwnd, msg, wParam, lParam);
		break;
	}
	return 0;
}

// 窗口的入库函数
int WINAPI WinMain(
	HINSTANCE hInstance, // 当前实例句柄
	HINSTANCE hPreventINnstance, // 前一个实例句柄
	PSTR pCmdLine, // 命令行参数
	int nCmdShow // 窗口显示方式
	) {
	// 1 注册一个窗口类
	WNDCLASS ws = {};
	LPCSTR CLASS_NAME = "MainWindow";
	ws.lpfnWndProc = winProc; // 窗口消息的处理函数
	ws.hInstance = hInstance; // 实例句柄
	ws.lpszClassName = CLASS_NAME;
	ws.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	ws.hCursor = LoadCursor(NULL, IDC_ARROW); // 光标
	ws.hIcon = LoadIconA(NULL, IDI_APPLICATION); // 图标
	ws.style = CS_HREDRAW | CS_VREDRAW; // 窗口大小发生变化时会重绘窗口
	if (!RegisterClass(&ws)) {
		MessageBox(NULL, "窗口注册失败", "错误", MB_OK | MB_ICONERROR);
		return 0;
	}
	// 2 创建窗口
	HWND hwnd = CreateWindow(
		CLASS_NAME, // 窗口类名
		"远程控制",
		WS_OVERLAPPEDWINDOW, // 窗口样式
		CW_USEDEFAULT, CW_USEDEFAULT, // 窗口 x y 坐标位置
		600, 400, // 窗口宽高
		NULL, // 父窗口的句柄
		NULL, // 菜单句柄
		hInstance, // 实例句柄
		NULL // 附加参数
	);
	if (hwnd == NULL) {
		// MessageBox 弹出一个选择框
		MessageBox(NULL, "窗口创建失败", "错误", MB_OK | MB_ICONERROR);
		return 0;
	}
	// 3 显示窗口
	ShowWindow(hwnd, nCmdShow);
	// 4 更新窗口
	UpdateWindow(hwnd);
	// 创建消息循环队列
	MSG msg = {0};
	while (GetMessage(&msg, NULL, 0, 0)) {
		// 翻译消息
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

// main函数是控制台的入口
//int main() {
//	//getchar();
//	//// 3 连接服务器
//	//if (connect(g_client_socket, (sockaddr*)&g_server_addr, sizeof(SOCKADDR_IN)) == SOCKET_ERROR) {
//	//	printf("server connect error\r\n");
//	//	return 0;
//	//}
//	//printf("server connect success\r\n");
//	//// 4 向服务器发送数据
//	//char buffer[1024];
//	//char* recv_buffer = (char*)malloc(RECV_BUFFER_LEN);
//	//int count = 0; // 记录发送数据的个数
//	//while (true) {
//	//	++count;
//	//	// 准备发送数据 sprintf：把一个格式化字符串写入缓冲区
//	//	//sprintf_s(buffer, "packet:%d", count);
//	//	// 接受用户输入 stdin：标准输入
//	//	printf("请输入要发送的数据：");
//	//	fgets(buffer, 1024, stdin);
//	//	// malloc：内存分配 m：memory alloc：分配 参数是字节数
//	//	//Packet* packet = (Packet*)malloc(sizeof(PacketHeader) + 10); // 这里的10是 packet:%d 的长度
//	//	//packet->header.magic = 0x55AA77CC; // 包头
//	//	//packet->header.cmd = 2000;
//	//	//packet->header.body_len = 10; // 数据长度
//	//	// 内存复制函数 _Dst
//	//	//memcpy(packet->body, buffer, 10);
//	//	Packet* send_packet = PackPacket(2000, buffer, 10);
//	//	send(g_client_socket, (char*)&send_packet->header.magic, send_packet->header.body_len + sizeof(PacketHeader), 0);
//	//	// malloc 是动态分配的内存，使用了要释放，不然会导致内存泄漏
//	//	free(send_packet);
//	//	printf("client send data:%s\r\n", buffer);
//	//	// 5 等待接收数据
//	//	int len = recv(g_client_socket, recv_buffer, RECV_BUFFER_LEN, 0);
//
//	//	if (len > 0) {
//	//		Packet* recv_packet = ParsePacket(recv_buffer, len);
//	//		printf("client recv packet->body:%s\r\n", recv_packet->body);
//	//		printf("client recv packet->header.magic:%x\r\n", recv_packet->header.magic);
//	//		printf("client recv packet->header.cmd:%d\r\n", recv_packet->header.cmd);
//	//		printf("client recv packet->header.body_len:%d\r\n", recv_packet->header.body_len);
//	//		free(recv_packet);
//	//	}
//	//	// Sleep可以让程序休眠（不执行）
//	//	// Sleep(10);
//	//}
//
//	//closesocket(g_client_socket);
//	//WSACleanup();
//	//return 0;
//}

Packet* PackPacket(int cmd, char* buffer, int buffer_len) {
	Packet* pck = (Packet*)malloc(buffer_len + sizeof(PacketHeader));
	pck->header.magic = 0x55AA77CC;
	pck->header.cmd = cmd;
	pck->header.body_len = buffer_len;
	if (buffer_len > 0 && buffer != NULL) {
		memcpy(pck->body, buffer, buffer_len);
	}
	return pck;
}

Packet* ParsePacket(char* buffer, int len) {
	// char char char char char char char char
	// 第一个char地址转为int指针，为什么转int指针，这样可以取他的值四个字节
	// magic cmd body_len data
	Packet pck;
	Packet* ppck;
	// 用来当前记录解析到哪个字节了
	int index = 0;
	// 4字节包头 4字节命令号 4字节数据长度 数据
	for (; index < len; index++) {
		// 找包头
		if (*(int*)(buffer + index) == 0x55AA77CC) { // 找到包头
			pck.header.magic = *(int*)(buffer + index);
			index += 4;
			break;
		}
	}
	pck.header.cmd = *(int*)(buffer + index);
	index += 4;
	pck.header.body_len = *(int*)(buffer + index);
	index += 4;
	// 获取数据
	if (pck.header.body_len > 0) {
		// 创建接受缓冲区
		ppck = (Packet*)malloc(sizeof(PacketHeader) + pck.header.body_len);
		// 拷贝用户数据
		memcpy(ppck->body, buffer + index, pck.header.body_len);
		// 拷贝包头
		memcpy(&ppck->header, &pck.header, sizeof(PacketHeader));
		return ppck;
	}
}

int InitSocket() {
	// 客户端网络编程步骤：创建 socket 连接
	// 1 初始化网络环境
	WSADATA wsdata;
	WSAStartup(MAKEWORD(2, 2), &wsdata);
	// 2 创建 socket 连接
	g_client_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (g_client_socket == INVALID_SOCKET) {
		printf("startup socket error");
		return 0;
	}
	g_server_addr.sin_family = AF_INET;
	g_server_addr.sin_port = htons(9999);
	g_server_addr.sin_addr.S_un.S_addr = inet_addr("172.26.211.87");
}