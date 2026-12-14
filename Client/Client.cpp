// 客户端

#include <stdio.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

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

int main() {
	// 客户端网络编程步骤：创建 socket 连接
	// 1 初始化网络环境
	WSADATA wsdata;
	WSAStartup(MAKEWORD(2, 2), &wsdata);
	// 2 创建 socket 连接
	SOCKET client_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (client_socket == INVALID_SOCKET) {
		printf("startup socket error");
		return 0;
	}
	SOCKADDR_IN server_addr;
	server_addr.sin_family = AF_INET;
	server_addr.sin_port = htons(9999);
	server_addr.sin_addr.S_un.S_addr = inet_addr("172.26.211.87");

	// 3 连接服务器
	if (connect(client_socket, (sockaddr*)&server_addr, sizeof(SOCKADDR_IN)) == SOCKET_ERROR) {
		printf("server connect error\r\n");
		return 0;
	}
	printf("server connect success\r\n");
	// 4 向服务器发送数据
	char buffer[1024] = "hello server";
	char recv_buffer[1024];
	int count = 0; // 记录发送数据的个数
	while (true) {
		++count;
		// 准备发送数据 sprintf：把一个格式化字符串写入缓冲区
		sprintf_s(buffer, "packet:%d", count);
		// 接受用户输入 stdin：标准输入
		//printf("请输入要发送的数据：");
		//fgets(buffer, 1024, stdin);
		// malloc：内存分配 m：memory alloc：分配 参数是字节数
		Packet* packet = (Packet*)malloc(sizeof(PacketHeader) + 10); // 这里的10是 packet:%d 的长度
		packet->header.magic = 0x55AA77CC; // 包头
		packet->header.cmd = 2000;
		packet->header.body_len = 10; // 数据长度
		// 内存复制函数 _Dst
		memcpy(packet->body, buffer, 10);
		send(client_socket, (char*)&packet->header.magic, packet->header.body_len + sizeof(PacketHeader), 0);
		// malloc 是动态分配的内存，使用了要释放，不然会导致内存泄漏
		free(packet);
		printf("client send data:%s\r\n", buffer);
		// 5 等待接收数据
		//int len = recv(client_socket, recv_buffer, 1024, 0);
		//if (len > 0) {
		//	printf("client recv data:%s\r\n", recv_buffer);
		//}
		// Sleep可以让程序休眠（不执行）
		Sleep(10);
	}

	closesocket(client_socket);
	WSACleanup();
	return 0;
}