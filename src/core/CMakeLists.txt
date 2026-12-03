configure_file(ProductInfo.h.in "${CMAKE_CURRENT_BINARY_DIR}/ProductInfo.h" @ONLY)

add_library(faxprogramm_core STATIC
    FaxJob.cpp
    FaxJob.h
    config/LegacyMigration.cpp
    config/LegacyMigration.h
    config/PasswordStore.cpp
    config/PasswordStore.h
    document/FaxTiff.cpp
    document/FaxTiff.h
    document/PdfRasterizer.cpp
    document/PdfRasterizer.h
    fax/FaxEngine.cpp
    fax/FaxEngine.h
    fax/HeaderText.cpp
    fax/HeaderText.h
    rtp/AudioPort.h
    rtp/G711.cpp
    rtp/G711.h
    rtp/RtpSession.cpp
    rtp/RtpSession.h
    sip/DigestAuth.cpp
    sip/DigestAuth.h
    sip/Sdp.cpp
    sip/Sdp.h
    sip/SipMessage.cpp
    sip/SipMessage.h
    sip/SipUserAgent.cpp
    sip/SipUserAgent.h
    transport/FaxTransport.cpp
    transport/FaxTransport.h
    transport/SipG711Transport.cpp
    transport/SipG711Transport.h
)

target_include_directories(faxprogramm_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_BINARY_DIR}")

target_link_libraries(faxprogramm_core
    PUBLIC
        Qt6::Core
        Qt6::Network
        Qt6::Gui
        Qt6::Pdf
    PRIVATE
        SpanDSP::SpanDSP
        TIFF::TIFF)

target_compile_definitions(faxprogramm_core PRIVATE
    FAXPROGRAMM_SPANDSP_NEW_API=$<BOOL:${FAXPROGRAMM_SPANDSP_NEW_API}>
    FAXPROGRAMM_SPANDSP_LOG_USER_DATA=$<BOOL:${FAXPROGRAMM_SPANDSP_LOG_USER_DATA}>
    QT_NO_CAST_FROM_ASCII)

if(FAXPROGRAMM_HAVE_KEYCHAIN)
    target_link_libraries(faxprogramm_core PRIVATE Qt6Keychain::Qt6Keychain)
    target_compile_definitions(faxprogramm_core PRIVATE FAXPROGRAMM_HAVE_KEYCHAIN)
endif()

faxprogramm_set_warnings(faxprogramm_core)
