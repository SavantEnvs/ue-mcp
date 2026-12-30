// Known-answer tests for the bridge's RFC 6455 frame codec (BridgeFrameCodec.cpp),
// built with the project's normal flags. Prints "SELFTEST passed=N failed=M".
#include "BridgeWebSocket.h"

static int Passed = 0, Failed = 0;
#define EXPECT(c) do { if (c) ++Passed; else { ++Failed; std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #c); } } while (0)

static TArray<uint8> Bytes(std::initializer_list<int> L)
{
	TArray<uint8> A;
	for (int v : L) A.Add((uint8)v);
	return A;
}

static TArray<uint8> Masked(uint8 Op, const std::string& P, bool Fin = true)
{
	const uint8 K[4] = {1, 2, 3, 4};
	TArray<uint8> A;
	A.Add((Fin ? 0x80 : 0) | Op);
	A.Add(0x80 | (uint8)P.size());
	for (int i = 0; i < 4; ++i) A.Add(K[i]);
	for (size_t i = 0; i < P.size(); ++i) A.Add((uint8)P[i] ^ K[i % 4]);
	return A;
}

static std::string Str(const TArray<uint8>& A)
{
	return std::string((const char*)A.GetData(), (size_t)A.Num());
}

int main()
{
	// Encoder
	{
		TArray<uint8> F = MCPFrameCodec::CreateTextFrame(FString("hi"));
		EXPECT(F.Num() == 4 && F[0] == 0x81 && F[1] == 2 && F[2] == 'h' && F[3] == 'i');
		F = MCPFrameCodec::CreateTextFrame(FString(std::string(200, 'a').c_str()));
		EXPECT(F.Num() == 204 && F[1] == 126 && F[2] == 0 && F[3] == 200);
		F = MCPFrameCodec::CreateTextFrame(FString(std::string(70000, 'a').c_str()));
		EXPECT(F.Num() == 70010 && F[1] == 127 && F[6] == 0 && F[7] == 1 && F[8] == 0x11 && F[9] == 0x70);
		TArray<uint8> P = Bytes({'x', 'y'});
		F = MCPFrameCodec::CreateControlFrame(EMCPWebSocketOpcode::Pong, P);
		EXPECT(F.Num() == 4 && F[0] == 0x8A && F[1] == 2 && F[2] == 'x');
		EXPECT(MCPFrameCodec::MaxMessageBytes() == 64ll * 1024 * 1024);
	}
	// Decoder: a masked text frame
	{
		TArray<uint8> B = Masked(0x1, "Hello");
		FMCPWebSocketFrame Fr; FString Err; uint16 Code = 0;
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::Decoded);
		EXPECT(Fr.Opcode == EMCPWebSocketOpcode::Text && Fr.bFinal && Str(Fr.Payload) == "Hello");
		EXPECT(B.Num() == 0);
	}
	// Two pipelined frames, second left in place after the first
	{
		TArray<uint8> B = Masked(0x1, "one", false);
		B.Append(Masked(0x0, "two"));
		FMCPWebSocketFrame Fr; FString Err; uint16 Code = 0;
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::Decoded);
		EXPECT(!Fr.bFinal && Str(Fr.Payload) == "one" && B.Num() == 6 + 3);
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::Decoded);
		EXPECT(Fr.Opcode == EMCPWebSocketOpcode::Continuation && Fr.bFinal && Str(Fr.Payload) == "two");
	}
	// Partial data consumes nothing
	{
		TArray<uint8> B = Masked(0x2, "abcdef");
		B.RemoveAt(B.Num() - 1, 1);
		const int32 N = B.Num();
		FMCPWebSocketFrame Fr; FString Err; uint16 Code = 0;
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::NeedMoreData && B.Num() == N);
		TArray<uint8> One = Bytes({0x81});
		EXPECT(MCPFrameCodec::Decode(One, Fr, Err, Code) == EMCPFrameDecode::NeedMoreData);
	}
	// 16-bit extended length
	{
		const std::string P(300, 'z');
		const uint8 K[4] = {9, 8, 7, 6};
		TArray<uint8> B = Bytes({0x81, 0x80 | 126, 0x01, 0x2C});
		for (int i = 0; i < 4; ++i) B.Add(K[i]);
		for (size_t i = 0; i < P.size(); ++i) B.Add((uint8)P[i] ^ K[i % 4]);
		FMCPWebSocketFrame Fr; FString Err; uint16 Code = 0;
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::Decoded && Str(Fr.Payload) == P);
	}
	// Protocol errors and their close codes
	{
		FMCPWebSocketFrame Fr; FString Err; uint16 Code = 0;
		TArray<uint8> B = Bytes({0x81, 0x01, 'a'}); // unmasked
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::ProtocolError && Code == 1002);
		B = Bytes({0xC1, 0x80, 0, 0, 0, 0}); // RSV1
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::ProtocolError && Code == 1002);
		B = Bytes({0x83, 0x80, 0, 0, 0, 0}); // reserved opcode 3
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::ProtocolError && Code == 1002);
		B = Bytes({0x09, 0x80, 0, 0, 0, 0}); // fragmented ping
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::ProtocolError && Code == 1002);
		B = Bytes({0x89, 0x80 | 126, 0, 126, 0, 0, 0, 0}); // ping of 126 bytes
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::ProtocolError && Code == 1002);
		B = Bytes({0x82, 0x80 | 127, 0x80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}); // high bit set
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::ProtocolError && Code == 1002);
		B = Bytes({0x82, 0x80 | 127, 0, 0, 0, 0, 0x10, 0, 0, 0, 0, 0, 0, 0}); // 256 MiB
		EXPECT(MCPFrameCodec::Decode(B, Fr, Err, Code) == EMCPFrameDecode::ProtocolError && Code == 1009);
	}
	std::printf("SELFTEST passed=%d failed=%d\n", Passed, Failed);
	return Failed == 0 ? 0 : 1;
}
