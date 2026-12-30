// Fuzzes the regex-based UCLASS/USTRUCT/UENUM/UPROPERTY/UFUNCTION scanner (src/codeintel/cpp-parser.ts).
import { parseHeader } from "../../src/codeintel/cpp-parser.js";

export function fuzz(data: Buffer): void {
  parseHeader(data.toString("utf8"), "Fuzz.h");
}
