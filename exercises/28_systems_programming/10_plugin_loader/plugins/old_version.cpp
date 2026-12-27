// Built against version 1 of the interface, which only had these two members.
struct plugin_api_v1 {
    int version;
    const char* name;
};
static const plugin_api_v1 api{1, "old"};
extern "C" const plugin_api_v1* plugin_entry(void) { return &api; }
