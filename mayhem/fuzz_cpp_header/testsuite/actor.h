#pragma once
UENUM(BlueprintType)
enum class EMode : uint8 { Idle UMETA(DisplayName="Idle"), Run, Jump = 4 };

USTRUCT(BlueprintType)
struct MYGAME_API FStats : public FTableRowBase { GENERATED_BODY() };

UCLASS(Blueprintable, meta=(Foo="Bar"))
class MYGAME_API AMyActor : public AActor
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere, BlueprintReadWrite) float Speed;
    UPROPERTY(VisibleAnywhere) TArray<FString> Names;
    UFUNCTION(BlueprintCallable) virtual void Fire(int32 Count);
};
