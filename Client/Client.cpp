// 客户端

#include <stdio.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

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
		send(client_socket, buffer, 20, 0);
		printf("client send data:%s\r\n", buffer);
		// 5 等待接收数据
		//int len = recv(client_socket, recv_buffer, 1024, 0);
		//if (len > 0) {
		//	printf("client recv data:%s\r\n", recv_buffer);
		//}
	}

	closesocket(client_socket);
	WSACleanup();
	return 0;
}