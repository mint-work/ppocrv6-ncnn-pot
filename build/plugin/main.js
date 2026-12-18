async function recognize(_base64, lang, options) {
    const { run, cacheDir, pluginDir } = options.utils;

    const result = await run(`${pluginDir}/ocr.exe`, [
        `${pluginDir}/config_tiny.json`,
        `${cacheDir}/pot_screenshot_cut.png`,
    ]);

    if (result.status !== 0) {
        throw Error(result.stderr || result.stdout);
    }

    const lines = result.stdout.split(/\r?\n/);
    const start = lines.findIndex((line) => line.includes('[Text]'));
    if (start < 0) {
        throw Error(result.stderr || result.stdout);
    }

    return lines
        .slice(start + 1)
        .map((line) => line.replace(/^\[[A-Z]\]\s*\[[^\]]+\]\s*/, '').trim())
        .filter(Boolean)
        .join('\n');
}
