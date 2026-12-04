cmake_minimum_required(VERSION 3.30.5)

# ------------------------
# Modern CMake policies
# ------------------------
if(POLICY CMP0156)
    cmake_policy(SET CMP0156 NEW)
endif()

if(POLICY CMP0175)
    cmake_policy(SET CMP0175 NEW)
endif()

project(YTX VERSION 26.4.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_SCAN_FOR_MODULES OFF)

# ------------------------
# Qt setup
# ------------------------
find_package(Qt6 REQUIRED COMPONENTS
    Widgets
    Gui
    Concurrent
    PrintSupport
    WebSockets
    LinguistTools
)

qt_standard_project_setup(REQUIRES 6.9)

if(CLANG_TIDY_EXE)
    # Will automatically use .clang-tidy config
    set(CMAKE_CXX_CLANG_TIDY ${CLANG_TIDY_EXE})
endif()

# Optionally enable debug build and flags set(CMAKE_BUILD_TYPE Debug) set(CMAKE_CXX_FLAGS_DEBUG
# "${CMAKE_CXX_FLAGS_DEBUG} -g")

# How to install OpenSSL for Qt / LLVM-MinGW on Windows
#
# Download and install MSYS2 from: https://www.msys2.org/
#
# Open the MSYS2 shell and update the system: pacman -Syu (Close the shell when prompted, then
# reopen and run again) pacman -Syu
#
# Launch "MSYS2 MinGW64" (important: NOT MSYS, NOT UCRT)
#
# Install OpenSSL for MinGW-w64: pacman -S mingw-w64-x86_64-openssl
#
# After installation, OpenSSL will be located at: D:/msys64/mingw64
#
# Use this path as OPENSSL_ROOT_DIR when building with Qt + LLVM-MinGW

if(APPLE)
    set(OPENSSL_ROOT_DIR "/opt/homebrew/opt/openssl@3")
    set(zstd_ROOT "/opt/homebrew/opt/zstd")
elseif(WIN32)
    set(OPENSSL_ROOT_DIR "D:/msys64/mingw64")
    set(zstd_ROOT "D:/msys64/mingw64")
endif()

find_package(zstd REQUIRED)
if(zstd_FOUND)
    message(STATUS "✅ zstd ${zstd_VERSION} found")
endif()

find_package(OpenSSL REQUIRED)
if(OpenSSL_FOUND)
    message(STATUS "✅ OpenSSL ${OPENSSL_VERSION} found")
    message(STATUS "   Include: ${OPENSSL_INCLUDE_DIR}")
    message(STATUS "   SSL Library: ${OPENSSL_SSL_LIBRARY}")
    message(STATUS "   Crypto Library: ${OPENSSL_CRYPTO_LIBRARY}")
endif()

# Include directories & external libs
add_subdirectory(external/yxlsx/)

# ------------------------
# Sources & resources
# ------------------------
set(BRC "${CMAKE_CURRENT_SOURCE_DIR}/resource/resource.brc")

# Auto-generated file lists

set(HEADERS
    audit/auditdialog.h
    audit/auditinfo.h
    audit/auditmodel.h
    audit/auditrow.h
    audit/audittextdelegate.h
    audit/audittextdialog.h
    component/arg/nodeinsertarg.h
    component/arg/orderwidgetarg.h
    component/arg/tablemodelarg.h
    component/config.h
    component/constant.h
    component/constantbool.h
    component/constantdouble.h
    component/constantint.h
    component/constantstring.h
    component/constantwebsocket.h
    component/headerinfo.h
    component/sectioncontex.h
    component/sectioninfo.h
    component/signalblocker.h
    component/using.h
    component/widgetcontex.h
    dashboard/balance_sheet/balancesheetdialog.h
    dashboard/balance_sheet/balancesheetmodel.h
    dashboard/balance_sheet/balancesheetrow.h
    dashboard/cash_flow_statement/cashflowcarriermodel.h
    dashboard/cash_flow_statement/cashflowspecialmodel.h
    dashboard/cash_flow_statement/cashflowstatementdialog.h
    dashboard/cash_flow_statement/cashflowstatementmodel.h
    dashboard/cash_flow_statement/cashflowstatementrow.h
    dashboard/cash_flow_statement/cashflowwrongmodel.h
    dashboard/income_statement/incomestatementdialog.h
    dashboard/income_statement/incomestatementmodel.h
    dashboard/income_statement/incomestatementrow.h
    dashboard/inventory_heat/inventoryheatdialog.h
    dashboard/inventory_heat/inventoryheatmodel.h
    dashboard/inventory_heat/inventoryheatrow.h
    dashboard/order_overview/orderoverviewmodel.h
    dashboard/order_overview/orderoverviewrow.h
    dashboard/order_overview/orderoverviewwidget.h
    dashboard/partner_heat/partnerheatdialog.h
    dashboard/partner_heat/partnerheatmodel.h
    dashboard/partner_heat/partnerheatrow.h
    delegate/boolstring.h
    delegate/color.h
    delegate/document.h
    delegate/double.h
    delegate/filtercomboboxdelegate.h
    delegate/filterdoubledelegate.h
    delegate/filterlineeditdelegate.h
    delegate/filterunit.h
    delegate/financeroledelegate.h
    delegate/intstring.h
    delegate/issuedtime.h
    delegate/line.h
    delegate/readonly/amountr.h
    delegate/readonly/boolcolorstringr.h
    delegate/readonly/boolstringr.h
    delegate/readonly/cashflownamer.h
    delegate/readonly/colorr.h
    delegate/readonly/documentr.h
    delegate/readonly/doublenonedecimalr.h
    delegate/readonly/doublenonezeror.h
    delegate/readonly/doubler.h
    delegate/readonly/financeforeignr.h
    delegate/readonly/financerolesdelegater.h
    delegate/readonly/intstringnonezeror.h
    delegate/readonly/intstringr.h
    delegate/readonly/issuedtimer.h
    delegate/readonly/nodenamer.h
    delegate/readonly/nodepathr.h
    delegate/readonly/percentagedelegater.h
    delegate/readonly/statusr.h
    delegate/rhsnode.h
    delegate/search/searchpathtabler.h
    delegate/search/searchpathtreer.h
    delegate/sectionpermissionsdelegate.h
    delegate/statusdelegate.h
    delegate/statustestdelegate.h
    delegate/styleditemdelegate.h
    delegate/tagdelegate.h
    delegate/workspaceroledelegate.h
    dialog/about.h
    dialog/authdialog.h
    dialog/deletenode/exactmatchconfirmdialog.h
    dialog/deletenode/leafdeletedialog.h
    dialog/editdocument.h
    dialog/editnodename.h
    dialog/editnodenameo.h
    dialog/insertnode/insertnodebranch.h
    dialog/insertnode/insertnodefit.h
    dialog/insertnode/insertnodep.h
    dialog/mergenode/leafmergedialog.h
    dialog/preferences.h
    dialog/userprofiledialog.h
    entryhub/entryhub.h
    entryhub/entryhubf.h
    entryhub/entryhubi.h
    entryhub/entryhubo.h
    entryhub/entryhubp.h
    entryhub/entryhubr.h
    entryhub/entryhubt.h
    enum/authenum.h
    enum/bindingmode.h
    enum/entryenum.h
    enum/nodeenum.h
    enum/section.h
    enum/stateenum.h
    enum/statusenum.h
    finance/finance_role.h
    finance/period_close/periodclosedialog.h
    finance/period_close/periodclosemodel.h
    global/collator.h
    global/concepts.h
    global/dailylogger.h
    global/entrypool.h
    global/entryshadowpool.h
    global/exporthub.h
    global/logininfo.h
    global/masterdataregistry.h
    global/nodepool.h
    global/partner_inventory_registry.h
    global/password_encryption.h
    global/printfull.h
    global/printhub.h
    global/printoverlay.h
    global/resourcepool.h
    global/tablesstation.h
    global/userprofile.h
    mainwindow/mainwindow.h
    order/settlement/settlement.h
    order/settlement/settlementprimarymodel.h
    order/settlement/settlementprimarywidget.h
    order/settlement/settlementsecondarymodel.h
    order/settlement/settlementsecondarywidget.h
    order/settlement_view/settlement_view.h
    order/settlement_view/settlement_view_model.h
    order/settlement_view/settlementviewwidget.h
    order/statement/statement.h
    order/statement/statementprimarymodel.h
    order/statement/statementprimarywidget.h
    order/statement/statementsecondarymodel.h
    order/statement/statementsecondarywidget.h
    order/statement/statementtertiarymodel.h
    order/statement/statementtertiarywidget.h
    search/dialog/searchdialog.h
    search/dialog/searchdialogf.h
    search/dialog/searchdialogi.h
    search/dialog/searchdialogo.h
    search/dialog/searchdialogp.h
    search/dialog/searchdialogr.h
    search/dialog/searchdialogt.h
    search/entry/searchentrymodel.h
    search/entry/searchentrymodelf.h
    search/entry/searchentrymodeli.h
    search/entry/searchentrymodelo.h
    search/entry/searchentrymodelp.h
    search/entry/searchentrymodelr.h
    search/entry/searchentrymodelt.h
    search/node/searchnodemodel.h
    search/node/searchnodemodelf.h
    search/node/searchnodemodeli.h
    search/node/searchnodemodelo.h
    search/node/searchnodemodelp.h
    search/node/searchnodemodelr.h
    search/node/searchnodemodelt.h
    table/dynamicsummarymodel.h
    table/entry.h
    table/entryshadow.h
    table/filterinputmodel.h
    table/filterproxymodel.h
    table/model/tablemodel.h
    table/model/tablemodeldouble.h
    table/model/tablemodelf.h
    table/model/tablemodeli.h
    table/model/tablemodelo.h
    table/model/tablemodelp.h
    table/model/tablemodelr.h
    table/model/tablemodelsingle.h
    table/model/tablemodelsingledeferred.h
    table/model/tablemodelt.h
    table/tablesummarymodel.h
    table/unitmodel.h
    table/widget/tablewidget.h
    table/widget/tablewidgetfipt.h
    table/widget/tablewidgeto.h
    table/widget/tablewidgetr.h
    tag/tagdialog.h
    tag/tagenum.h
    tag/tagicon.h
    tag/tagmodel.h
    tag/tagrow.h
    tree/excludeidfiltermodel.h
    tree/includesetfiltermodel.h
    tree/itemmodel.h
    tree/model/treemodel.h
    tree/model/treemodelf.h
    tree/model/treemodeli.h
    tree/model/treemodelo.h
    tree/model/treemodelp.h
    tree/model/treemodelr.h
    tree/model/treemodelt.h
    tree/node.h
    tree/widget/treewidget.h
    tree/widget/treewidgetf.h
    tree/widget/treewidgetit.h
    tree/widget/treewidgeto.h
    tree/widget/treewidgetp.h
    tree/widget/treewidgetr.h
    utils/daterange.h
    utils/delta.h
    utils/entryutils.h
    utils/mainutils.h
    utils/mainwindowutils.h
    utils/nodeutils.h
    utils/pathutils.h
    utils/tagutils.h
    utils/templateutils.h
    websocket/jsongen.h
    websocket/websocket.h
    widget/combobox.h
    widget/dateedit.h
    widget/datetimeedit.h
    widget/doublespinbox.h
    widget/filtertableview.h
    widget/lineedit.h
    widget/spinbox.h
    widget/treeview.h
    workspace/sectionpermissions.h
    workspace/workspacedialog.h
    workspace/workspacemodel.h
    workspace/workspacerole.h
    workspace/workspacerow.h
)

set(SOURCES
    audit/auditdialog.cc
    audit/auditmodel.cc
    audit/auditrow.cc
    audit/audittextdelegate.cc
    audit/audittextdialog.cc
    dashboard/balance_sheet/balancesheetdialog.cc
    dashboard/balance_sheet/balancesheetmodel.cc
    dashboard/cash_flow_statement/cashflowcarriermodel.cc
    dashboard/cash_flow_statement/cashflowspecialmodel.cc
    dashboard/cash_flow_statement/cashflowstatementdialog.cc
    dashboard/cash_flow_statement/cashflowstatementmodel.cc
    dashboard/cash_flow_statement/cashflowwrongmodel.cc
    dashboard/income_statement/incomestatementdialog.cc
    dashboard/income_statement/incomestatementmodel.cc
    dashboard/inventory_heat/inventoryheatdialog.cc
    dashboard/inventory_heat/inventoryheatmodel.cc
    dashboard/order_overview/orderoverviewmodel.cc
    dashboard/order_overview/orderoverviewwidget.cc
    dashboard/partner_heat/partnerheatdialog.cc
    dashboard/partner_heat/partnerheatmodel.cc
    delegate/boolstring.cc
    delegate/color.cc
    delegate/document.cc
    delegate/double.cc
    delegate/filtercomboboxdelegate.cc
    delegate/filterdoubledelegate.cc
    delegate/filterlineeditdelegate.cc
    delegate/filterunit.cc
    delegate/financeroledelegate.cc
    delegate/intstring.cc
    delegate/issuedtime.cc
    delegate/line.cc
    delegate/readonly/amountr.cc
    delegate/readonly/boolcolorstringr.cc
    delegate/readonly/boolstringr.cc
    delegate/readonly/cashflownamer.cc
    delegate/readonly/colorr.cc
    delegate/readonly/documentr.cc
    delegate/readonly/doublenonedecimalr.cc
    delegate/readonly/doublenonezeror.cc
    delegate/readonly/doubler.cc
    delegate/readonly/financeforeignr.cc
    delegate/readonly/financerolesdelegater.cc
    delegate/readonly/intstringnonezeror.cc
    delegate/readonly/intstringr.cc
    delegate/readonly/issuedtimer.cc
    delegate/readonly/nodenamer.cc
    delegate/readonly/nodepathr.cc
    delegate/readonly/percentagedelegater.cc
    delegate/readonly/statusr.cc
    delegate/rhsnode.cc
    delegate/search/searchpathtabler.cc
    delegate/search/searchpathtreer.cc
    delegate/sectionpermissionsdelegate.cc
    delegate/statusdelegate.cc
    delegate/statustestdelegate.cc
    delegate/styleditemdelegate.cc
    delegate/tagdelegate.cc
    delegate/workspaceroledelegate.cc
    dialog/about.cc
    dialog/authdialog.cc
    dialog/deletenode/exactmatchconfirmdialog.cc
    dialog/deletenode/leafdeletedialog.cc
    dialog/editdocument.cc
    dialog/editnodename.cc
    dialog/editnodenameo.cc
    dialog/insertnode/insertnodebranch.cc
    dialog/insertnode/insertnodefit.cc
    dialog/insertnode/insertnodep.cc
    dialog/mergenode/leafmergedialog.cc
    dialog/preferences.cc
    dialog/userprofiledialog.cc
    entryhub/entryhub.cc
    entryhub/entryhubf.cc
    entryhub/entryhubi.cc
    entryhub/entryhubo.cc
    entryhub/entryhubp.cc
    entryhub/entryhubr.cc
    entryhub/entryhubt.cc
    finance/finance_role.cc
    finance/period_close/periodclosedialog.cc
    finance/period_close/periodclosemodel.cc
    global/dailylogger.cc
    global/exporthub.cc
    global/logininfo.cc
    global/partner_inventory_registry.cc
    global/password_encryption.cc
    global/printfull.cc
    global/printhub.cc
    global/printoverlay.cc
    global/tablesstation.cc
    main.cc
    mainwindow/mainwindow.cc
    mainwindow/mainwindow_account.cc
    mainwindow/mainwindow_audit.cc
    mainwindow/mainwindow_auth.cc
    mainwindow/mainwindow_balance_sheet.cc
    mainwindow/mainwindow_cash_flow_statement.cc
    mainwindow/mainwindow_connect.cc
    mainwindow/mainwindow_context.cc
    mainwindow/mainwindow_delegate.cc
    mainwindow/mainwindow_entry.cc
    mainwindow/mainwindow_global.cc
    mainwindow/mainwindow_header.cc
    mainwindow/mainwindow_income_statement.cc
    mainwindow/mainwindow_inventory_heat.cc
    mainwindow/mainwindow_local.cc
    mainwindow/mainwindow_node.cc
    mainwindow/mainwindow_node_remove.cc
    mainwindow/mainwindow_order.cc
    mainwindow/mainwindow_order_overview.cc
    mainwindow/mainwindow_partner_heat.cc
    mainwindow/mainwindow_period_close.cc
    mainwindow/mainwindow_reimbursement.cc
    mainwindow/mainwindow_search.cc
    mainwindow/mainwindow_settlement.cc
    mainwindow/mainwindow_settlement_view.cc
    mainwindow/mainwindow_statement.cc
    mainwindow/mainwindow_tab_widget.cc
    mainwindow/mainwindow_tag.cc
    mainwindow/mainwindow_view.cc
    order/settlement/settlement.cc
    order/settlement/settlementprimarymodel.cc
    order/settlement/settlementprimarywidget.cc
    order/settlement/settlementsecondarymodel.cc
    order/settlement/settlementsecondarywidget.cc
    order/settlement_view/settlement_view_model.cc
    order/settlement_view/settlementviewwidget.cc
    order/statement/statementprimarymodel.cc
    order/statement/statementprimarywidget.cc
    order/statement/statementsecondarymodel.cc
    order/statement/statementsecondarywidget.cc
    order/statement/statementtertiarymodel.cc
    order/statement/statementtertiarywidget.cc
    search/dialog/searchdialog.cc
    search/dialog/searchdialogf.cc
    search/dialog/searchdialogi.cc
    search/dialog/searchdialogo.cc
    search/dialog/searchdialogp.cc
    search/dialog/searchdialogr.cc
    search/dialog/searchdialogt.cc
    search/entry/searchentrymodel.cc
    search/entry/searchentrymodelf.cc
    search/entry/searchentrymodeli.cc
    search/entry/searchentrymodelo.cc
    search/entry/searchentrymodelp.cc
    search/entry/searchentrymodelr.cc
    search/entry/searchentrymodelt.cc
    search/node/searchnodemodel.cc
    search/node/searchnodemodelf.cc
    search/node/searchnodemodeli.cc
    search/node/searchnodemodelo.cc
    search/node/searchnodemodelp.cc
    search/node/searchnodemodelr.cc
    search/node/searchnodemodelt.cc
    table/dynamicsummarymodel.cc
    table/entry.cc
    table/entryshadow.cc
    table/filterinputmodel.cc
    table/filterproxymodel.cc
    table/model/tablemodel.cc
    table/model/tablemodeldouble.cc
    table/model/tablemodelf.cc
    table/model/tablemodeli.cc
    table/model/tablemodelo.cc
    table/model/tablemodelp.cc
    table/model/tablemodelr.cc
    table/model/tablemodelsingle.cc
    table/model/tablemodelsingledeferred.cc
    table/model/tablemodelt.cc
    table/tablesummarymodel.cc
    table/unitmodel.cc
    table/widget/tablewidgetfipt.cc
    table/widget/tablewidgeto.cc
    table/widget/tablewidgetr.cc
    tag/tagdialog.cc
    tag/tagmodel.cc
    tree/itemmodel.cc
    tree/model/treemodel.cc
    tree/model/treemodelf.cc
    tree/model/treemodeli.cc
    tree/model/treemodelo.cc
    tree/model/treemodelp.cc
    tree/model/treemodelr.cc
    tree/model/treemodelt.cc
    tree/node.cc
    tree/widget/treewidgetf.cc
    tree/widget/treewidgetit.cc
    tree/widget/treewidgeto.cc
    tree/widget/treewidgetp.cc
    tree/widget/treewidgetr.cc
    utils/mainwindowutils.cc
    utils/nodeutils.cc
    utils/pathutils.cc
    utils/tagutils.cc
    websocket/jsongen.cc
    websocket/websocket.cc
    widget/dateedit.cc
    widget/datetimeedit.cc
    widget/treeview.cc
    workspace/sectionpermissions.cc
    workspace/workspacedialog.cc
    workspace/workspacemodel.cc
    workspace/workspacerole.cc
)

set(UIS
    audit/auditdialog.ui
    audit/audittextdialog.ui
    dashboard/balance_sheet/balancesheetdialog.ui
    dashboard/cash_flow_statement/cashflowstatementdialog.ui
    dashboard/income_statement/incomestatementdialog.ui
    dashboard/inventory_heat/inventoryheatdialog.ui
    dashboard/order_overview/orderoverviewwidget.ui
    dashboard/partner_heat/partnerheatdialog.ui
    dialog/about.ui
    dialog/authdialog.ui
    dialog/deletenode/exactmatchconfirmdialog.ui
    dialog/deletenode/leafdeletedialog.ui
    dialog/editdocument.ui
    dialog/editnodename.ui
    dialog/editnodenameo.ui
    dialog/insertnode/insertnodebranch.ui
    dialog/insertnode/insertnodefit.ui
    dialog/insertnode/insertnodep.ui
    dialog/mergenode/leafmergedialog.ui
    dialog/preferences.ui
    dialog/userprofiledialog.ui
    finance/period_close/periodclosedialog.ui
    mainwindow/mainwindow.ui
    order/settlement/settlementprimarywidget.ui
    order/settlement/settlementsecondarywidget.ui
    order/settlement_view/settlementviewwidget.ui
    order/statement/statementprimarywidget.ui
    order/statement/statementsecondarywidget.ui
    order/statement/statementtertiarywidget.ui
    search/dialog/searchdialog.ui
    table/widget/tablewidgetfipt.ui
    table/widget/tablewidgeto.ui
    table/widget/tablewidgetr.ui
    tag/tagdialog.ui
    tree/widget/treewidgetf.ui
    tree/widget/treewidgetit.ui
    tree/widget/treewidgeto.ui
    tree/widget/treewidgetp.ui
    tree/widget/treewidgetr.ui
    workspace/workspacedialog.ui
)

# ------------------------
# Platform-specific setup
# ------------------------
if(APPLE)
    set(ICON_MAC "${CMAKE_CURRENT_SOURCE_DIR}/resource/logo/logo.icns")
    set_source_files_properties(
        ${ICON_MAC}
        ${BRC}
        PROPERTIES MACOSX_PACKAGE_LOCATION "Resources"
    )

    qt_add_executable(${PROJECT_NAME} MACOSX_BUNDLE ${ICON_MAC})

    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/Info.plist"
        "${CMAKE_CURRENT_BINARY_DIR}/Info.plist"
        @ONLY
    )

    # Bundle properties
    set_target_properties(
        ${PROJECT_NAME}
        PROPERTIES
            MACOSX_BUNDLE TRUE
            MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    )

    # Post-build: copy "print" folder into .app bundle's Resources
    add_custom_command(
        TARGET ${PROJECT_NAME}
        POST_BUILD
        COMMAND
            ${CMAKE_COMMAND} -E rm -rf
            "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>/Contents/Resources/print_template"
        COMMAND
            ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/print_template"
            "$<TARGET_BUNDLE_DIR:${PROJECT_NAME}>/Contents/Resources/print_template"
    )

elseif(WIN32)
    set(WINRC
        "C:/Program Files (x86)/Windows Kits/10/bin/10.0.26100.0/x86/rc.exe"
    )

    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/Info.rc"
        "${CMAKE_CURRENT_BINARY_DIR}/Info.rc"
        @ONLY
    )

    set(INFO_RC "${CMAKE_CURRENT_BINARY_DIR}/Info.rc")
    qt_add_executable(${PROJECT_NAME} WIN32 ${INFO_RC})

    add_custom_command(
        TARGET ${PROJECT_NAME}
        POST_BUILD
        COMMAND
            ${CMAKE_COMMAND} -E rm -rf
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/print_template"
        COMMAND
            ${CMAKE_COMMAND} -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/print_template"
            "$<TARGET_FILE_DIR:${PROJECT_NAME}>/print_template"
    )

    # Linux or other platforms
else()
    qt_add_executable(${PROJECT_NAME})
endif()

# ------------------------
# Qt Translations
# ------------------------
# Note: - Only one TS file can be listed here, otherwise CMake will not work correctly. - Replace
# YTX_zh_CN.ts with the language you need, for example: YTX_ja.ts   # Japanese YTX_de.ts   # German
#
# Workflow: 1. In Qt Creator: Projects -> Build & Run -> Build -> Build Steps -> Details -> Targets
# Enable "update_translations". 2. Build the project. -> This will extract all translatable text
# into the TS file. 3. Open the TS file in Qt Linguist and add translations. 4. In Qt Linguist,
# choose: File -> Release -> This will generate the corresponding .qm file. 5. Use the .qm file in
# your application (via QTranslator).
qt_add_translations(${PROJECT_NAME} TS_FILES resource/I18N/ytx_zh_CN.ts)

target_include_directories(${PROJECT_NAME} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_sources(${PROJECT_NAME} PRIVATE ${SOURCES} ${HEADERS} ${UIS} ${BRC})

# ------------------------
# Define compile-time macros
# ------------------------
target_compile_definitions(
    ${PROJECT_NAME}
    PRIVATE
        QT_USE_QSTRINGBUILDER
        QT_USE_FAST_OPERATOR_PLUS
        QT_DISABLE_DEPRECATED_BEFORE=0x060900
        PROJECT_SOURCE_DIR="${CMAKE_SOURCE_DIR}"
        APP_VERSION="${PROJECT_VERSION}"
)

# ------------------------
# Compiler options
# ------------------------

# GCC/Clang specific warning options
if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|GNU")
    target_compile_options(
        ${PROJECT_NAME}
        PRIVATE
            -Wall
            -Wextra
            -Wconversion
            -Wunused
            -Wunused-function
            -Wunused-parameter
            -Wunused-variable
            -Wunused-const-variable
            -Wunreachable-code
            -Wno-shorten-64-to-32
            -Wswitch
            -Wswitch-enum
    )

    if(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        target_compile_options(
            ${PROJECT_NAME}
            PRIVATE
                -Wunused-member-function
                -Wunneeded-internal-declaration
        )
    endif()
endif()

# MSVC specific warning options (optional, to elevate warning level on Windows)
if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    target_compile_options(
        ${PROJECT_NAME}
        PRIVATE
            /W4 # Warning level 4 (equivalent to high warnings like -Wall)
            /wd4244 # Disable double to int conversion warning (corresponding to part of
            # -Wconversion)
            /wd4267 # Disable size_t to int conversion warning (corresponding to
            # -Wno-shorten-64-to-32)
    )
endif()

# Link required libraries
target_link_libraries(
    ${PROJECT_NAME}
    PRIVATE
        Qt6::Widgets
        Qt6::Concurrent
        Qt6::PrintSupport
        Qt6::WebSockets
        YXlsx::YXlsx
        OpenSSL::SSL
        OpenSSL::Crypto
        zstd::libzstd_static
)

# -----------------------------
# Option to enable AddressSanitizer
# -----------------------------
# ENABLE_ASAN: ON  -> Enable ASan for Debug builds OFF -> Disable ASan
option(ENABLE_ASAN "Enable AddressSanitizer" OFF)

# -----------------------------
# Configure AddressSanitizer for Debug builds
# -----------------------------
# Notes: 1. We use generator expressions $<$<CONFIG:Debug>:...> so that ASan is only enabled for
# Debug configuration. 2. This works for both single-config generators (Makefile/Ninja) and
# multi-config generators (Xcode, Visual Studio). 3. ASan runtime must be linked; we add
# -fsanitize=address to both compile and link. 4. The -fno-omit-frame-pointer flag ensures proper
# stack traces in ASan reports. 5. -g adds debug symbols; optimization level defaults to Debug (-O0
# or -O1).
if(ENABLE_ASAN AND (CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang|GNU"))
    message(STATUS "✅ Enabling AddressSanitizer for Debug targets")

    # Add compile flags for Debug builds
    target_compile_options(
        ${PROJECT_NAME}
        PRIVATE
            $<$<CONFIG:Debug>:
            -fsanitize=address,undefined
            -fno-omit-frame-pointer
            -g
            >
    )

    # Add link flags for Debug builds
    target_link_options(
        ${PROJECT_NAME}
        PRIVATE
            $<$<CONFIG:Debug>:
            -fsanitize=address,undefined
            >
    )
endif()

option(YTX_BUILD_TESTS "Build YTX tests" OFF)
if(YTX_BUILD_TESTS)
    enable_testing()
    add_subdirectory(test)
endif()