#ifndef MU_APP_GUIAPP_H
#define MU_APP_GUIAPP_H

#include <functional>
#include <vector>
#include <memory>

#include "global/internal/baseapplication.h"
#include "../cmdoptions.h"

#include "modularity/imodulesetup.h"
#include "global/globalmodule.h"

#include "modularity/ioc.h"
#include "global/iapplication.h"
#include "accessibility/iaccessibilitycontroller.h"
#include "autobot/iautobot.h"
#include "multiinstances/imultiinstancesprovider.h"
#include "appshell/iappshellconfiguration.h"
#include "appshell/internal/istartupscenario.h"
#include "importexport/guitarpro/iguitarproconfiguration.h"
#include "update/iupdatescenario.h"

namespace mu::app {
class GuiApp : public muse::BaseApplication, public std::enable_shared_from_this<GuiApp>
{
    muse::Inject<muse::IApplication> muapplication;
    muse::Inject<muse::accessibility::IAccessibilityController> accessibilityController;
    muse::Inject<muse::autobot::IAutobot> autobot;
    muse::Inject<muse::mi::IMultiInstancesProvider> multiInstancesProvider;
    muse::Inject<appshell::IAppShellConfiguration> appshellConfiguration;
    muse::Inject<appshell::IStartupScenario> startupScenario;
    muse::Inject<muse::update::IUpdateScenario> updateScenario;
    muse::Inject<iex::guitarpro::IGuitarProConfiguration> guitarProConfiguration;

public:
    GuiApp(const CmdOptions& options, const muse::modularity::ContextPtr& ctx);

    void addModule(muse::modularity::IModuleSetup* module);

    void perform() override;
    void finish() override;

private:
    void applyCommandLineOptions(const CmdOptions& options);
    void callAfterStartup(const std::function<void()>& func);

    CmdOptions m_options;

    //! NOTE Separately to initialize logger and profiler as early as possible
    muse::GlobalModule m_globalModule;

    std::vector<muse::modularity::IModuleSetup*> m_modules;
};
}

#endif // MU_APP_GUIAPP_H
