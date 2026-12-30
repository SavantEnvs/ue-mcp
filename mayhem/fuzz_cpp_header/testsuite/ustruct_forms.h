USTRUCT()
struct FPlain { GENERATED_BODY() };
USTRUCT(BlueprintType, meta=(HasNativeMake="X"))
struct GAME_API FDerived : public FTableRowBase
{
    GENERATED_BODY()
    UPROPERTY(EditAnywhere) int32 Count = 0;
    UPROPERTY(EditAnywhere, meta=(ClampMin="0")) FString Label;
};
USTRUCT(Atomic)
struct FNoBody;
