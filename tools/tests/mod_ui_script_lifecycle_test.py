from pathlib import Path

root = Path(__file__).resolve().parents[2]
tdb = (root / 'runtime/src/loader/tdb_lua.cpp').read_text(encoding='utf-8')
ui = (root / 'runtime/src/loader/mod_ui.cpp').read_text(encoding='utf-8')

load = tdb[tdb.index('bool load_scripts('):tdb.index('\nbool initialize_resident(')]
assert 'if (!in_ui_frame)' in load
assert 'pending_script_directories.push_back(directory)' in load
assert 'return true;' in load.split('std::vector<fs::path> scripts;', 1)[0]
assert 'mod_lua::call_ui_callback' in load

service = tdb[tdb.index('void service_resident_scripts()'):tdb.index('\nsize_t prepare_player_probe(')]
assert 'load_scripts(resident_vm.get(), directory, true)' in service

frame = ui[ui.index('void mod_lua::service_ui_frame()'):ui.index('\nvoid mod_lua::open_imgui(')]
assert frame.index('ImGui::NewFrame();') < frame.index('drawing = true;')
assert frame.index('drawing = true;') < frame.index('if (resident_scripts_pending())')
assert frame.index('ImGui::Begin("###MOD script initialization"') < frame.index('service_resident_scripts();')
assert frame.index('service_resident_scripts();') < frame.index('ImGui::End();')
print('deferred Lua/ImGui load lifecycle: OK')
