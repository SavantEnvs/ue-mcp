// Fuzzes the Unreal .ini readers behind read_config (src/codeintel/ue-ini.ts).
import { parseIni, parseIniDocument } from "../../src/codeintel/ue-ini.js";

export function fuzz(data: Buffer): void {
  const text = data.toString("utf8");
  parseIni(text);
  parseIniDocument(text);
}
