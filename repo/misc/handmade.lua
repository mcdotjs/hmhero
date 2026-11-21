-- Build & run Handmade Hero from Neovim.
--
-- Load once per session:  :source repo/misc/handmade.lua
--
--   :HandmadeBuild   save all, build; compiler output goes to the quickfix list
--   :HandmadeRun     start the last built exe
--   :HandmadeGo      build, then run if the build succeeded

local function winpath(path)
    return (vim.fs.normalize(path):gsub("/", "\\"))
end

local misc_dir  = vim.fs.dirname(vim.fn.fnamemodify(debug.getinfo(1, "S").source:sub(2), ":p"))
local repo_dir  = vim.fs.dirname(misc_dir)
local root_dir  = vim.fs.dirname(repo_dir)

local shell_bat = winpath(misc_dir .. "/shell.bat")
local code_dir  = winpath(repo_dir .. "/code")
local build_bat = code_dir .. "\\build.bat"
local build_dir = winpath(root_dir .. "/build")
local exe       = build_dir .. "\\win32_handmade.exe"

-- cl.exe output looks like:  C:\...\handmade.cpp(42): error C2065: 'x': undeclared identifier
local errorformat = table.concat({
    "%f(%l\\,%c): fatal %trror %m",
    "%f(%l): fatal %trror %m",
    "%f(%l\\,%c): %t%*[^ ] %m",
    "%f(%l): %t%*[^ ] %m",
}, ",")

local building = false

local function build(on_success)
    if building then
        vim.notify("Build already running", vim.log.levels.WARN)
        return
    end

    vim.cmd("silent! wall")

    -- Remove the old exe so a failed build can't leave a stale one behind
    -- (build.bat ends with popd, so its exit code doesn't reflect cl's)
    if vim.uv.fs_stat(exe) and not os.remove(exe) then
        vim.notify("Can't replace win32_handmade.exe - is the game still running?", vim.log.levels.ERROR)
        return
    end

    building = true
    vim.notify("Building...")

    -- build.bat uses paths relative to code\, so it has to run from there
    vim.system({ "cmd", "/d", "/c", "call", shell_bat, "&&", "call", build_bat },
        { cwd = code_dir, text = true },
        vim.schedule_wrap(function(result)
            building = false

            -- cl prints its banner to stderr and diagnostics to stdout
            local output = (result.stderr or "") .. (result.stdout or "")
            vim.fn.setqflist({}, " ", {
                title = "Handmade build",
                lines = vim.split(output, "\r?\n", { trimempty = true }),
                efm   = errorformat,
            })

            if vim.uv.fs_stat(exe) then
                vim.notify("Build succeeded")
                if on_success then on_success() end
            else
                vim.notify("Build failed", vim.log.levels.ERROR)
                vim.cmd("copen")
            end
        end))
end

local function run()
    if not vim.uv.fs_stat(exe) then
        vim.notify("win32_handmade.exe isn't built yet", vim.log.levels.ERROR)
        return
    end

    -- Detached with no stdio, so the game doesn't hold Neovim's pipes and survives closing Neovim
    local handle, err
    handle, err = vim.uv.spawn(exe, { cwd = build_dir, detached = true }, function()
        handle:close()
    end)
    if not handle then
        vim.notify("Failed to start game: " .. err, vim.log.levels.ERROR)
    end
end

vim.api.nvim_create_user_command("HandmadeBuild", function() build() end, { desc = "Build Handmade Hero" })
vim.api.nvim_create_user_command("HandmadeRun", function() run() end, { desc = "Run Handmade Hero" })
vim.api.nvim_create_user_command("HandmadeGo", function() build(run) end, { desc = "Build and run Handmade Hero" })
