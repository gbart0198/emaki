// Gives Pi the emaki command as a tool of its own, so that it can work on a board without a shell.
import { spawn } from "node:child_process";
import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { Type } from "typebox";

export default function (pi: ExtensionAPI) {
  pi.registerTool({
    name: "emaki",
    label: "Emaki",
    description:
      "Runs the emaki command, which reads and changes boards in the Emaki notes app. args are its words, one each: " +
      '["show"], ["look"], ["add", "# Title\\nText", "--below", "b4"], ["connect", "b4", "b7", "door"], ["guide"] for everything. ' +
      "`look` answers with the path of a picture; open it with the read tool. input is given to the command as standard input, for batch.",
    parameters: Type.Object({
      args: Type.Array(Type.String(), { description: "The words after `emaki`" }),
      input: Type.Optional(Type.String({ description: "Standard input, such as the JSON steps for batch" })),
    }),
    async execute(_id, params, signal) {
      const text = await new Promise<string>((done, fail) => {
        const run = spawn("emaki", params.args, { signal, windowsHide: true });
        let out = "";
        run.stdout.on("data", (d) => (out += d));
        run.stderr.on("data", (d) => (out += d));
        run.on("error", fail);
        run.on("close", (code) => (code === 0 ? done(out) : fail(new Error(out || `emaki ended with ${code}`))));
        run.stdin.end(params.input ?? "");
      });
      return { content: [{ type: "text", text: text || "done" }], details: {} };
    },
  });
}
