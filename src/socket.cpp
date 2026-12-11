#include "socket.h"

#include <string>
#include <unordered_map>

#define INCOMING_BUFFER_SIZE 0x3200
#define OUTGOING_BUFFER_SIZE 0x500000

#define PACKET_ID_MAPPING_LOOKUP 0x67

// ---------------------------------------------------------------------------
// Wire helpers
// ---------------------------------------------------------------------------

char* VAPE_RecieveSocketMessage(PSOCKET_CTX ctx) {

	int read;
	char* tempBuffer;
	char* returnBuffer;
	int index;
	char readBuffer[8];

	readBuffer[0] = '\0';
	tempBuffer = new char[INCOMING_BUFFER_SIZE];
	index = 0;
	do {
		read = recv(ctx->socket, readBuffer, 1, NULL);
		returnBuffer = tempBuffer;
		if (readBuffer[0] == '\n') break;
		// resize return buffer if payload recieved is larger than the payload size.
		if (INCOMING_BUFFER_SIZE - 1 < index) {
			returnBuffer = new char[index + INCOMING_BUFFER_SIZE];
			memcpy(returnBuffer, tempBuffer, index);
			delete[] tempBuffer;
		}
		returnBuffer[index] = readBuffer[0];
		index = index + 1;
		tempBuffer = returnBuffer;
	} while (0 < read);
	returnBuffer[index] = '\0'; // insert end of buffer.

	return returnBuffer;
}

void Vape_SendSocketMessage(PSOCKET_CTX ctx, char* payload){

	int len;
	int index;

	index = -1;
	do {
		index++;
	} while (payload[index] != '\0');

	len = index;

	memcpy(ctx->buffer, payload, len);

	send(ctx->socket, ctx->buffer, len, 0);
	send(ctx->socket, "\n", 1, 0);

	memset(ctx->buffer, 0, OUTGOING_BUFFER_SIZE);
}

void SocketOpen(PSOCKET_CTX ctx, void* unknown, int i) {

	ctx->socket = INVALID_SOCKET;
	// 2000 for Lite, not used in V4
	ctx->some_int = i;
	ctx->buffer = new char[OUTGOING_BUFFER_SIZE];

	WSADATA data;
	WSAStartup(MAKEWORD(2, 2), &data);


	addrinfo hints{};
	hints.ai_family = AF_UNSPEC;
	hints.ai_socktype = SOCK_STREAM;
	hints.ai_protocol = IPPROTO_TCP;

	addrinfo* result;
	getaddrinfo("127.0.0.1", NULL, &hints, &result);

	addrinfo* next;
	next = result;

	while (next != NULL) {
		ctx->socket = socket(next->ai_family, next->ai_socktype, next->ai_family);
		if (ctx->socket == INVALID_SOCKET) {
			// goto SetupForgeEventListener;
		}
		if (connect(ctx->socket, next->ai_addr, next->ai_addrlen) != -1) break;
		closesocket(ctx->socket);
		ctx->socket = INVALID_SOCKET;
		next = next->ai_next;
	}
	freeaddrinfo(result);

	if (ctx->socket != INVALID_SOCKET) {
		const char opt = '\x01';
		setsockopt(ctx->socket, IPPROTO_TCP, TCP_NODELAY, &opt, sizeof(opt));
	}
}

void SocketClose(PSOCKET_CTX ctx, void* param_2, bool param_3)
{
	//undefined2* puVar1;

	if (param_3) {
		//puVar1 = (undefined2*)param_1->buffer;
		//*puVar1 = 0x3031;
		//*(undefined*)(puVar1 + 1) = 0x31;
		ctx->buffer[3] = '\0';
		send(ctx->socket, ctx->buffer, 3, 0);
		send(ctx->socket, "\n", 1, 0);
		memset(ctx->buffer, 0, OUTGOING_BUFFER_SIZE);
	}
	shutdown(ctx->socket, 1);
	closesocket(ctx->socket);
	WSACleanup();
	free(ctx->buffer);
	return;
}

// ---------------------------------------------------------------------------
// Packet dispatch
// ---------------------------------------------------------------------------
//
// The dispatch table below was recovered from LiteDLL.dll. The decompiler
// emitted raw function pointers (PTR_FUN_1801d8de0 and friends), so each slot
// is given a name here instead; the ids and their grouping are unchanged.
//
//   < 1001 : 1000, then 101..114
//   >= 1001: 1001..1004
//
// Only id 103 (PACKET_ID_MAPPING_LOOKUP) is self-describing in the original
// sources; the remaining bodies still need the payload layouts that the
// decompiler could not recover.

typedef void(*pPacketHandler)(void* param_2, PSOCKET_CTX ctx);

static void HandlerUnimplemented(void* param_2, PSOCKET_CTX ctx) {
	(void)param_2;
	(void)ctx;
}

// Every class the client resolves goes through here before it is defined, so
// this is the first handler that has to work for anything else to matter.
static std::unordered_map<std::string, std::string>* g_mappings = nullptr;

static void HandlerMappingLookup(void* param_2, PSOCKET_CTX ctx) {
	(void)param_2;
	if (g_mappings == nullptr) {
		g_mappings = new std::unordered_map<std::string, std::string>();
	}

	char* request = VAPE_RecieveSocketMessage(ctx);
	if (request == nullptr) return;

	// request: "mapped/Name"  ->  reply: "obf/Name" (or empty when unknown)
	std::unordered_map<std::string, std::string>::const_iterator it =
		g_mappings->find(request);
	if (it != g_mappings->end()) {
		Vape_SendSocketMessage(ctx, const_cast<char*>(it->second.c_str()));
	} else {
		Vape_SendSocketMessage(ctx, const_cast<char*>(""));
	}

	free(request);
}

pPacketHandler HandleSocketPacket(int packetId) {

	if (packetId < 0x3e9) {
		if (packetId == 1000) {
			return HandlerUnimplemented;
		}
		switch (packetId) {
		case 100:                      // close
			return NULL;
		case 101:
			return HandlerUnimplemented;
		case 102:
			return HandlerUnimplemented;
		case 103:                      // PACKET_ID_MAPPING_LOOKUP
			return HandlerMappingLookup;
		case 104:
			return HandlerUnimplemented;
		case 105:
			return HandlerUnimplemented;
		case 106:
			return HandlerUnimplemented;
		case 107:
			return HandlerUnimplemented;
		case 108:
			return HandlerUnimplemented;
		case 110:
			return HandlerUnimplemented;
		case 111:
			return HandlerUnimplemented;
		case 112:
			return HandlerUnimplemented;
		case 113:
			return HandlerUnimplemented;
		case 114:
			return HandlerUnimplemented;
		}
	}
	else {
		if (packetId == 1001) {
			return HandlerUnimplemented;
		}
		if (packetId == 1002) {
			return HandlerUnimplemented;
		}
		if (packetId == 1003) {
			return HandlerUnimplemented;
		}
		if (packetId == 1004) {
			return HandlerUnimplemented;
		}
	}
	return NULL;
}


void e(void* param_1, void* param_2, PSOCKET_CTX ctx) {
	while (true) {
		int packetId;
		char* _Str;
		pPacketHandler handler;

		while (true) {
			_Str = VAPE_RecieveSocketMessage(ctx);
			packetId = atoi(_Str);
			free(_Str);
			if (packetId == 100) break;
			handler = HandleSocketPacket(packetId);
			if (handler != NULL) {
				handler(param_2, ctx);
			}
		}
	}
}
