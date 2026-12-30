// Fuzzes the bridge's RFC 6455 frame decoder (MCPFrameCodec::Decode), the first
// code that touches bytes a local WebSocket peer sends to the editor bridge.
// The real BridgeFrameCodec.cpp is compiled in; only the UE core types come
// from mayhem/shim/CoreMinimal.h.
#include "BridgeWebSocket.h"

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* Data, size_t Size)
{
	// The receive buffer is a raw byte stream, exactly as the connection loop
	// accumulates it; the decoder is called repeatedly, as the loop does, so
	// pipelined frames and the consumed-bytes bookkeeping are exercised too.
	TArray<uint8> Buffer;
	Buffer.Append(Data, (int32)Size);

	for (;;)
	{
		FMCPWebSocketFrame Frame;
		FString Error;
		uint16 CloseCode = 0;
		const int32 Before = Buffer.Num();
		const EMCPFrameDecode R = MCPFrameCodec::Decode(Buffer, Frame, Error, CloseCode);
		if (R == EMCPFrameDecode::Decoded)
		{
			if (Buffer.Num() >= Before) __builtin_trap(); // a decoded frame must consume bytes
			continue;
		}
		if (R == EMCPFrameDecode::ProtocolError && CloseCode != 1002 && CloseCode != 1009) __builtin_trap();
		break;
	}

	// The encoders take the same untrusted bytes as a message / control payload.
	FString Msg(std::string((const char*)Data, Size).c_str());
	TArray<uint8> Enc = MCPFrameCodec::CreateTextFrame(Msg);
	if (Enc.Num() < 2) __builtin_trap();
	TArray<uint8> Payload;
	Payload.Append(Data, (int32)Size);
	MCPFrameCodec::CreateControlFrame(EMCPWebSocketOpcode::Ping, Payload);
	return 0;
}
