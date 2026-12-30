// UCLASS with specifiers and meta, namespaces, comments
namespace MyNs {
/* block comment UCLASS(Fake) */
UCLASS(Blueprintable, BlueprintType, meta=(DisplayName="X", Tooltip="a b"))
class GAME_API UMyObject : public UObject, public IInterface, public Other::Base
{
    GENERATED_BODY()
};
UCLASS()
class ASimple : public AActor { GENERATED_BODY() };
UCLASS(Abstract)
class UNoParent {
};
}
