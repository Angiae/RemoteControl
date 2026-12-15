// 服务端

#include <stdio.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")
#define RECV_BUFFER_SIZE 1024 * 1024 * 1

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

enum CMD
{
	CMD_SCREEN = 1,
	CMD_MOUSE = 2,
	CMD_KEYBOARD = 4,
	CMD_TSETCONNECT = 2026,
};

// 告诉编译器这个函数存在
Packet* ParsePacket(char* buffer, int len);
Packet* PackPacket(int cmd, char* buffer, int buffer_len);
int GetPacketLen(Packet* packet);
int InitServer();

int HandleCommand(Packet* packet);
int HandleScreen(Packet* packet);
int HandleMouse(Packet* packet);
int HandelKeyboard(Packet* packet);
int HandleTestConnect(Packet* packet);

SOCKET g_server_socket;
SOCKET g_client_socket;

int main() {
	//if (InitServer() != 0) {
	//	printf("启动服务失败");
	//	return 0;
	//}
	//// 5 等待客户端链接，会返回客户端socket
	//SOCKADDR_IN client_addr;
	//int client_addr_len = sizeof(SOCKADDR_IN);
	//// 会阻塞等待 等待客户端链接
	//printf("waiting client connect\r\n");
	//SOCKET client_socket = accept(g_server_socket, (sockaddr*)&client_addr, &client_addr_len);
	//printf("client connect success\r\n");
	//// 6 等待客户端 socket 发送数据
	//char* buffer = (char*)malloc(RECV_BUFFER_SIZE);
	//// 记录缓冲区当前数据的长度
	//static int index = 0;
	//while (true) { // 永久的接收数据
	//	int len = recv(client_socket, buffer + index, RECV_BUFFER_SIZE - index, 0);
	//	index += len; // index = 5
	//	Packet* packet = ParsePacket(buffer, index); // 假设解析了3个字节
	//	index -= GetPacketLen(packet); // index - 3 = 2
	//	memmove(buffer, buffer + GetPacketLen(packet), index);
	//	HandleCommand(packet);
	//	free(packet);
	//}

	//// 程序结束 关闭套接字
	//closesocket(client_socket);
	//closesocket(g_server_socket);
	//// 清除网络环境
	//WSACleanup();

	HandleScreen(NULL);
	return 0;
}

int HandleCommand(Packet* packet) {
	int ret = 0;
	switch (packet->header.cmd)
	{
	case CMD_SCREEN: // 发送屏幕命令
		ret = HandleScreen(packet);
		break;
	case CMD_MOUSE: // 发送鼠标命令
		ret = HandleMouse(packet);
		break;
	case CMD_KEYBOARD: // 发送键盘命令
		ret = HandelKeyboard(packet);
		break;
	case CMD_TSETCONNECT: // 发送测试命令
		ret = HandleTestConnect(packet);
		break;
	default:
		break;
	}
	return ret;
}
#include <atlimage.h>
#include <ShellScalingApi.h>
int HandleScreen(Packet* packet) {
	// 开启DPI的动态感知-才能拿到真实的屏幕宽高
	SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
	// 获取本地屏幕
	// 1 创建一个image对象
	CImage image;
	// 2 拿到屏幕的上下文
	HDC hScreen = GetDC(NULL);
	// 3 拿到屏幕的像素位宽
	int bitWidth = GetDeviceCaps(hScreen, BITSPIXEL);
	printf("bitWidth:%d\r\n", bitWidth);
	// 4 拿到屏幕的宽高（以像素为单位）
	int sWidth = GetSystemMetrics(SM_CXSCREEN);
	int sHeight = GetSystemMetrics(SM_CYSCREEN);

	printf("width:%d height:%d", sWidth, sHeight);
	image.Create(sWidth, sHeight, bitWidth);
	// 5 把屏幕数据复制到image里面
	BitBlt(image.GetDC(), 0, 0, sWidth, sHeight, hScreen, 0, 0, SRCCOPY);
	// 释放屏幕的上下文
	ReleaseDC(NULL, hScreen);
	// 转为一个网络流
	// image.Save("test.png", ::Gdiplus::ImageFormatPNG);
	// 从堆上申请一块可变化的空间
	HGLOBAL hMen = GlobalAlloc(GMEM_MOVEABLE, 0);
	if (hMen == NULL) {
		// 分配空间失败
		return -1;
	}
	// 创建一个内存流，这里
	IStream* pStream = NULL;
	HRESULT ret = CreateStreamOnHGlobal(hMen, true, &pStream);
	if (ret == S_OK) {
		// 将文件保存到内存流里面 schar char char char echar pStream = echar
		image.Save(pStream, ::Gdiplus::ImageFormatPNG);
		// 将流指针放到开头 pStream = schar STREAM_SEEK_SET：开头
		LARGE_INTEGER lg = {0};
		pStream->Seek(lg, STREAM_SEEK_SET, NULL);
		// 接下来获取这个流指针
		char* pdata = (char*)GlobalLock(hMen);
		// 获取流长度
		int len = GlobalSize(hMen);
		// 发送数据
		Packet* packet = PackPacket(CMD_SCREEN, pdata, len);
		send(g_client_socket, (char*)&packet->header.magic, sizeof(PacketHeader) + packet->header.body_len, 0);
		free(packet);
		// 解锁内存
		GlobalUnlock(hMen);
	}
	// 释放流指针
	pStream->Release();
	// 释放全局内存
	GlobalFree(hMen);
	image.ReleaseDC();
	// 通过网络发送
	return 0;
}

int HandleMouse(Packet* packet) {
	return 0;
}

int HandelKeyboard(Packet* packet) {
	return 0;
}

int HandleTestConnect(Packet* packet) {
	return 0;
}

int GetPacketLen(Packet* packet) {
	if (packet != NULL) {
		return packet->header.body_len + sizeof(PacketHeader);
	}
}

Packet* ParsePacket(char* buffer, int len) {
	// magic cmd body_len data
	Packet pck;
	Packet* ppck;
	// 用来当前记录解析到哪个字节了
	int index = 0;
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
		ppck = (Packet*)malloc(sizeof(PacketHeader) + pck.header.body_len);
		// 拷贝用户数据
		memcpy(ppck->body, buffer + index, pck.header.body_len);
		// 拷贝包头
		memcpy(&ppck->header, &pck.header, sizeof(PacketHeader));
		return ppck;
	}
}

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

int InitServer() {
	// 服务端网络编程步骤：
	// 1 初始化socket环境
	WSADATA wsdata;
	WSAStartup(MAKEWORD(2, 2), &wsdata);
	// 2 创建服务器socket AF_INET：使用IPv4 SOCK_STREAM：使用TCP协议 SOCK_DGRAM：UDP协议
	g_server_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (g_server_socket == INVALID_SOCKET) {
		printf("startup server socket error\r\n");
		return -1;
	}
	// 3 给服务器socket绑定地址
	// 准备一个地址
	SOCKADDR_IN server_addr;
	server_addr.sin_family = AF_INET;  // IPv4协议
	server_addr.sin_port = htons(9999); // 0~65535 端口号 / 转为网络字节序
	server_addr.sin_addr.S_un.S_addr = inet_addr("172.26.211.87"); // 0.0.0.0 监听服务器上所有的ip
	if (bind(g_server_socket, (sockaddr*)&server_addr, sizeof(SOCKADDR_IN)) == SOCKET_ERROR) {
		printf("bind server socket error\r\n");
		return -2;
	}
	// 4 开启服务器socket监听 backlog：允许完成三次握手的客户端数量
	if (listen(g_server_socket, 1) == SOCKET_ERROR) {
		printf("start listen error\r\n");
		return -3;
	}
	return 0;
}