class AThing : public AActor {
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="X") float Speed;
    UPROPERTY() TArray<FString> Names;
    UPROPERTY() TMap<FName, int32> Map;
    UPROPERTY() TSet<int32> Set;
    UPROPERTY() TSubclassOf<AActor> Cls;
    UPROPERTY() TSoftObjectPtr<UTexture2D> Soft;
    UPROPERTY() TObjectPtr<UObject> Obj;
    UPROPERTY() TWeakObjectPtr<AActor> Weak;
    UPROPERTY(VisibleAnywhere) UStaticMeshComponent* Mesh;
    UPROPERTY() const FVector& Ref;
    UPROPERTY() Ns::EType Value;
};
