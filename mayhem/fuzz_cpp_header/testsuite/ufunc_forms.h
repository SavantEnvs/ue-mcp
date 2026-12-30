class AThing {
    UFUNCTION(BlueprintCallable, Category="X") void Fire(int32 Count);
    UFUNCTION() virtual bool IsOk() const;
    UFUNCTION(BlueprintPure) static float Compute(float A);
    UFUNCTION(Server, Reliable) virtual static TArray<int32>* Many();
    UFUNCTION(Exec) FString Name::Qualified(const FString& S);
    UFUNCTION(BlueprintImplementableEvent) TMap<FName,int32> Bad();
};
