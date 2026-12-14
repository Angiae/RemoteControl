// 服务端

#include <stdio.h>
#include <windows.h>

#pragma comment(lib, "ws2_32.lib")

int main() {
	// 服务端网络编程步骤：
	// 1 初始化socket环境
	WSADATA wsdata;
	WSAStartup(MAKEWORD(2, 2), &wsdata);
	// 2 创建服务器socket AF_INET：使用IPv4 SOCK_STREAM：使用TCP协议 SOCK_DGRAM：UDP协议
	SOCKET server_socket = socket(AF_INET, SOCK_STREAM, 0);
	if (server_socket == INVALID_SOCKET) {
		printf("startup server socket error\r\n");
		return 0;
	}
	// 3 给服务器socket绑定地址
	// 准备一个地址
	SOCKADDR_IN server_addr;
	server_addr.sin_family = AF_INET;  // IPv4协议
	server_addr.sin_port = htons(9999); // 0~65535 端口号 / 转为网络字节序
	server_addr.sin_addr.S_un.S_addr = inet_addr("172.26.211.87"); // 0.0.0.0 监听服务器上所有的ip
	if (bind(server_socket, (sockaddr*)&server_addr, sizeof(SOCKADDR_IN)) == SOCKET_ERROR) {
		printf("bind server socket error\r\n");
		return 0;
	}
	// 4 开启服务器socket监听 backlog：允许完成三次握手的客户端数量
	if (listen(server_socket, 1) == SOCKET_ERROR) {
		printf("start listen error\r\n");
		return 0;
	}
	// 5 等待客户端链接，会返回客户端socket
	SOCKADDR_IN client_addr;
	int client_addr_len = sizeof(SOCKADDR_IN);
	// 会阻塞等待 等待客户端链接
	printf("waiting client connect\r\n");
	SOCKET client_socket = accept(server_socket, (sockaddr*)&client_addr, &client_addr_len);
	printf("client connect success\r\n");
	// 6 等待客户端 socket 发送数据
	char buffer[1024];
	while (true) { // 永久的接收数据
		// 返回接收到数据的长度 recv：阻塞等待接受数据
		int len = recv(client_socket, buffer, 1024, 0);
		fwrite(buffer, 1, len, stdout);
		fwrite("\r\n----\r\n", 1, 8, stdout);
		// printf("server recv data:%s\r\n", buffer);
		// 7 发送数据
		//send(client_socket, buffer, 1024, 0);
		//printf("send recv data:%s\r\n", buffer);
		// 模拟一下服务器处理命令（耗时一秒）
		Sleep(1000);
	}
	// 程序结束 关闭套接字
	closesocket(client_socket);
	closesocket(server_socket);
	// 清除网络环境
	WSACleanup();
	return 0;
}