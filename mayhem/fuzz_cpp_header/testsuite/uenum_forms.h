UENUM()
enum EOld { A, B };
UENUM(BlueprintType)
enum class EKind : uint8
{
    None UMETA(DisplayName="None"),
    // comment value
    First = 1 UMETA(DisplayName="First", Hidden),
    Second = (1 << 1),
    Third UMETA(Hidden)
};
UENUM(Flags)
enum class EFlag
