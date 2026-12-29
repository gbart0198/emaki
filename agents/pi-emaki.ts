// Gives Pi the emaki command as a tool of its own, so that it can work on a board without a shell.
import { spawn } from "node:child_process";
import { existsSync, realpathSync } from "node:fs";
import { dirname, isAbsolute, relative, resolve, sep } from "node:path";
import type { ExtensionAPI } from "@earendil-works/pi-coding-agent";
import { Type } from "typebox";

// Where a file really is, also one that is not there yet.
function real(path: string): string {
  let up = resolve(path);
  const rest: string[] = [];
  while (!existsSync(up) && dirname(up) !== up) {
    rest.unshift(up.slice(dirname(up).length).replace(/^[\\/]+/, ""));
    up = dirname(up);
  }
  return [realpathSync.native(up), ...rest].join(sep);
}

export default function (pi: ExtensionAPI) {
  // Asked from a board, Pi changes files in the project folder and nowhere else.
  pi.on("tool_call", async (event) => {
    if (event.toolName !== "edit" && event.toolName !== "write") return;
    const project = process.env.EMAKI_PROJECT;
    const path = String((event.input as { path?: unknown }).path ?? "");
    const inside = project && path ? relative(real(project), real(path)) : "..";
    if (inside.startsWith("..") || isAbsolute(inside)) return { block: true, reason: "Only files in the project folder may be changed." };
  });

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
