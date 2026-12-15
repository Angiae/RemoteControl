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

// 告诉编译器这个函数存在
Packet* ParsePacket(char* buffer, int len);
Packet* PackPacket(int cmd, char* buffer, int buffer_len);
int GetPacketLen(Packet* packet);
int InitServer();
SOCKET g_server_socket;

int main() {
	InitServer();
	// 5 等待客户端链接，会返回客户端socket
	SOCKADDR_IN client_addr;
	int client_addr_len = sizeof(SOCKADDR_IN);
	// 会阻塞等待 等待客户端链接
	printf("waiting client connect\r\n");
	SOCKET client_socket = accept(g_server_socket, (sockaddr*)&client_addr, &client_addr_len);
	printf("client connect success\r\n");
	// 6 等待客户端 socket 发送数据
	char* buffer = (char*)malloc(RECV_BUFFER_SIZE);
	// 记录缓冲区当前数据的长度
	static int index = 0;
	while (true) { // 永久的接收数据
		// 返回接收到数据的长度 recv：阻塞等待接受数据
		// char char char char char:接收到的数据
		// char char char char：第一次用了四个字节，还剩一个字节没用
		// char 
		// char(nchar) nchar nchar nchar nchar：第二次接受到的数据
		// char nchar nchar nchar nchar nchar
		// RECV_BUFFER_SIZE - index 剩余缓冲区大小
		int len = recv(client_socket, buffer + index, RECV_BUFFER_SIZE - index, 0);
		index += len; // index = 5
		// 依照协议解析数据-把数据读出来
		// char char char char char
		// 把缓冲区总长度传进
		Packet* packet = ParsePacket(buffer, index); // 假设解析了3个字节
		index -= GetPacketLen(packet); // index - 3 = 2
		// 清理已经解析的数据
		// char1 char2 char3 : char4 char5 index = 5
		memmove(buffer, buffer + GetPacketLen(packet), index);
		// char4 char5 0 0 0 0 
		// 一个可持续的缓冲区就准备好了
		// 换种打印方式 fwrite buffer stdout：标准输出（控制台）
		//fwrite(buffer, 1, len, stdout);
		//fwrite("\r\n----\r\n", 1, 8, stdout);
		printf("server recv packet->body:%s\r\n", packet->body);
		printf("server recv packet->header.magic:%x\r\n", packet->header.magic);
		printf("server recv packet->header.cmd:%d\r\n", packet->header.cmd);
		printf("server recv packet->header.body_len:%d\r\n", packet->header.body_len);
		printf("----------------\r\n");
		// 7 发送数据
		Packet* pck = PackPacket(packet->header.cmd, packet->body, packet->header.body_len);
		free(packet);
		send(client_socket, (char*)&pck->header.magic, 1024, 0);
		printf("send recv data:%s\r\n", pck->body);
		// 模拟一下服务器处理命令（耗时一秒）
		// Sleep(500);
	}
	// 程序结束 关闭套接字
	closesocket(client_socket);
	closesocket(g_server_socket);
	// 清除网络环境
	WSACleanup();
	return 0;
}

int GetPacketLen(Packet* packet) {
	if (packet != NULL) {
		return packet->header.body_len + sizeof(PacketHeader);
	}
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
		return 0;
	}
	// 3 给服务器socket绑定地址
	// 准备一个地址
	SOCKADDR_IN server_addr;
	server_addr.sin_family = AF_INET;  // IPv4协议
	server_addr.sin_port = htons(9999); // 0~65535 端口号 / 转为网络字节序
	server_addr.sin_addr.S_un.S_addr = inet_addr("172.26.211.87"); // 0.0.0.0 监听服务器上所有的ip
	if (bind(g_server_socket, (sockaddr*)&server_addr, sizeof(SOCKADDR_IN)) == SOCKET_ERROR) {
		printf("bind server socket error\r\n");
		return 0;
	}
	// 4 开启服务器socket监听 backlog：允许完成三次握手的客户端数量
	if (listen(g_server_socket, 1) == SOCKET_ERROR) {
		printf("start listen error\r\n");
		return 0;
	}
}