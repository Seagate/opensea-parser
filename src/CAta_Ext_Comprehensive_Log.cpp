// CAta_Ext_Comprehensive_Log.cpp
//
//
// Do NOT modify or remove this copyright and license
//
// Copyright (c) 2014 - 2026 Seagate Technology LLC and/or its Affiliates
//
// This software is subject to the terms of the Mozilla Public
// License, v. 2.0. If a copy of the MPL was not distributed with this
// file, You can obtain one at http://mozilla.org/MPL/2.0/.
//
// ******************************************************************************************
// CAta_Ext_Comprehensive_Log.cpp

#include "CAta_Ext_Comprehensive_Log.h"


using namespace opensea_parser;
//-----------------------------------------------------------------------------
//
//! \fn CExtComp::CExtComp()
//
//! \brief
//!   Description: Class constructor
//
//
//---------------------------------------------------------------------------
CExtComp::CExtComp()
    :v_Buff()
    , m_logSize(0)
    , m_name("Ext Comp Log")
    , m_status(eReturnValues::IN_PROGRESS)
    , m_fileName(false)
{

}
//-----------------------------------------------------------------------------
//
//! \fn CExtComp::CExtComp()
//
//! \brief
//!   Description: Class constructor
//
//
//---------------------------------------------------------------------------
CExtComp::CExtComp(uint8_t *buffer, size_t logSize, JSONNODE *masterData)
    :v_Buff()
    , m_logSize(logSize)
    , m_name("Ext Comp Log")
    , m_status(eReturnValues::IN_PROGRESS)
    , m_fileName(false)
{

    if (buffer != M_NULLPTR)                           // if the buffer is null then exit something did go right
    {
        v_Buff.resize(m_logSize);  // Resize vector before copying!
        safe_memmove(v_Buff.data(),logSize, buffer, logSize);
        m_status = eReturnValues::IN_PROGRESS;
        m_status = parse_Ext_Comp_Log(masterData);
    }
    else
    {
        m_status = eReturnValues::FAILURE;
    }

}
//-----------------------------------------------------------------------------
//
//! \fn CExtComp::CExtComp()
//
//! \brief
//!   Description: Class constructor
//
//
//---------------------------------------------------------------------------
CExtComp::CExtComp(const std::string &fileName)
    :v_Buff()
    , m_logSize()
    , m_name("Ext Comp Log")
    , m_status(eReturnValues::IN_PROGRESS)
    , m_fileName(true)
{
    CLog *cCLog;
    cCLog = new CLog(fileName,true);
    if (cCLog->get_Log_Status() == eReturnValues::SUCCESS)
    {
        cCLog->get_vBuffer(v_Buff);
        if (v_Buff.size() != 0)
        {
            m_logSize = cCLog->get_Size();

            sLogPageStruct *idCheck;
            idCheck = reinterpret_cast<sLogPageStruct*>(&v_Buff.at(0));
            byte_Swap_16(&idCheck->pageLength);
            if (IsScsiLogPage(idCheck->pageLength, idCheck->pageCode) == false)
            {
                byte_Swap_16(&idCheck->pageLength);  // now that we know it's not scsi we need to flip the bytes back
                m_status = eReturnValues::SUCCESS;
            }
            else
            {
                m_status = eReturnValues::BAD_PARAMETER;
            }
        }
        else
        {
            m_status = eReturnValues::FAILURE;
        }
    }
    else
    {
        m_status = cCLog->get_Log_Status();
    }
    delete (cCLog);
}
//-----------------------------------------------------------------------------
//
//! \fn CExtComp::~CExtComp()
//
//! \brief
//!   Description: Class deconstructor 
//
//
//---------------------------------------------------------------------------
CExtComp::~CExtComp()
{

}
//-----------------------------------------------------------------------------
//
//! \fn Ext_Comp::get_State_Meaning()
//
//! \brief
//!   Description: parse the state and find the string meaning
//
//  Entry:
//! \param stateMeaning  = string to put the information in
//! \param state = parsed out state
//
//  Exit:
//!   \return eReturnValues eReturnValues::SUCCESS
//
//---------------------------------------------------------------------------
eReturnValues CExtComp::get_State_Meaning(std::string *stateMeaning, uint8_t state)
{
    switch (state)
    {
    case 0x0:
    {
        stateMeaning->assign("Unknown");
        break;
    }
    case 0x1:
    {
        stateMeaning->assign("Sleep");
        break;
    }
    case 0x2:
    {
        stateMeaning->assign("Standby");
        break;
    }
    case 0x3:
    {
        stateMeaning->assign("Active/Idle");
        break;
    }
    case 0x4:
    default:
    {
        stateMeaning->assign("Vendor Specific");
        break;
    }

    }
    return eReturnValues::SUCCESS;
}
namespace
{
    // layout of one 512 byte Extended Comprehensive SMART Error Log structure
    const uint32_t EXT_COMP_HEADER_SIZE         = 4;     //!< bytes in front of the first opcode content
    const uint32_t EXT_COMP_CMD_SIZE            = 18;    //!< size of one command data structure
    const uint32_t EXT_COMP_ERROR_SIZE          = 34;    //!< size of one error data structure
    const uint32_t EXT_COMP_CMDS_PER_OPCODE     = 5;     //!< command data structures in one opcode content
    const uint32_t EXT_COMP_OPCODES_PER_SECTOR  = 4;     //!< opcode contents in one 512 byte structure

    // returns value as 0x + upper case hex, zero padded to width digits
    std::string hex_String(uint64_t value, int width)
    {
        std::ostringstream temp;
        temp << "0x" << std::hex << std::uppercase << std::setfill('0') << std::setw(width) << value;
        return temp.str();
    }
}
//-----------------------------------------------------------------------------
//
//! \fn CExtComp::add_Ext_Comp_Header_Info()
//
//! \brief
//!   Description: add the version, index and device error count. These are only in the first structure.
//
//  Entry:
//! \param EComp = json node of the structure the data is added to
//
//  Exit:
//!   \return void
//
//---------------------------------------------------------------------------
void CExtComp::add_Ext_Comp_Header_Info(JSONNODE *EComp)
{
    json_push_back(EComp, json_new_i("Ext Comp SMART Log Version", static_cast<int>(v_Buff[0])));
    json_push_back(EComp, json_new_i("Ext Comp Log Index", static_cast<int>(v_Buff.at(2))));
    json_push_back(EComp, json_new_i("Ext Comp Device Error Count", static_cast<int>(v_Buff.at(500))));
}
//-----------------------------------------------------------------------------
//
//! \fn CExtComp::parse_Ext_Comp_Command_Data()
//
//! \brief
//!   Description: parse one command data structure and add it to the opcode node
//
//  Entry:
//! \param cmdNumber = number of the command data structure, used in the node name
//! \param wOffset = offset of the command data in the buffer, moved to the next structure on return
//! \param opcode = json node of the opcode content the data is added to
//! \param deviceControl = the device control value that was read, the error data of the opcode reports it
//
//  Exit:
//!   \return void
//
//---------------------------------------------------------------------------
void CExtComp::parse_Ext_Comp_Command_Data(uint32_t cmdNumber, uint32_t &wOffset, JSONNODE *opcode, uint8_t &deviceControl)
{
    deviceControl = v_Buff.at(wOffset);
    uint16_t featureField = v_Buff.at(wOffset + 1);
    uint16_t countField = v_Buff.at(wOffset + 3);
    uint16_t lowLBA = v_Buff.at(wOffset + 5);
    uint16_t midLBA = v_Buff.at(wOffset + 7);
    uint16_t hiLBA = v_Buff.at(wOffset + 9);
    uint8_t  deviceHead = v_Buff.at(wOffset + 11);
    uint8_t  commandField = v_Buff.at(wOffset + 12);
    uint32_t timeStamp = v_Buff.at(wOffset + 14);
    word_Swap_32(&timeStamp);
    wOffset += EXT_COMP_CMD_SIZE;
#if defined _DEBUG
    printf("\nControl  Feature  Count  lowLBA   midLBA  hiLBA device  command  timeStamp");
    printf("\n0x%02x     0x%04x   0x%04x 0x%04x   0x%04x  0x%04x 0x%02x   0x%02x      %u \n", \
        deviceControl, \
        featureField, \
        countField, \
        lowLBA, \
        midLBA, \
        hiLBA, \
        deviceHead, \
        commandField, \
        timeStamp);
#endif
    std::ostringstream name;
    name << "Command Data Structure " << std::dec << cmdNumber;
    JSONNODE *cmdNode = json_new(JSON_NODE);
    json_set_name(cmdNode, name.str().c_str());

    json_push_back(cmdNode, json_new_a("Device Control", hex_String(deviceControl, 2).c_str()));
    json_push_back(cmdNode, json_new_a("Feature Field", hex_String(featureField, 4).c_str()));
    json_push_back(cmdNode, json_new_a("Count Field", hex_String(countField, 4).c_str()));
    json_push_back(cmdNode, json_new_a("lowLBA", hex_String(lowLBA, 4).c_str()));
    json_push_back(cmdNode, json_new_a("CmidLBA", hex_String(midLBA, 4).c_str()));
    json_push_back(cmdNode, json_new_a("hiLBA", hex_String(hiLBA, 4).c_str()));
    json_push_back(cmdNode, json_new_a("Device Head", hex_String(deviceHead, 2).c_str()));
    json_push_back(cmdNode, json_new_a("Command Field", hex_String(commandField, 2).c_str()));
    json_push_back(cmdNode, json_new_i("Time Stamp", static_cast<int>(timeStamp)));

    json_push_back(opcode, cmdNode);
}
//-----------------------------------------------------------------------------
//
//! \fn CExtComp::parse_Ext_Comp_Error_Data()
//
//! \brief
//!   Description: parse the error data structure that follows the command data of an opcode and add it to the opcode node
//
//  Entry:
//! \param wOffset = offset of the error data in the buffer, moved to the next structure on return
//! \param deviceControl = device control of the last command data structure, it is reported as the device
//! \param opcode = json node of the opcode content the data is added to
//
//  Exit:
//!   \return void
//
//---------------------------------------------------------------------------
void CExtComp::parse_Ext_Comp_Error_Data(uint32_t &wOffset, uint8_t deviceControl, JSONNODE *opcode)
{
    uint8_t  errorField = v_Buff.at(wOffset + 1);
    uint16_t countField = v_Buff.at(wOffset + 3);
    uint16_t lowLBA = v_Buff.at(wOffset + 5);
    uint16_t midLBA = v_Buff.at(wOffset + 7);
    uint16_t hiLBA = v_Buff.at(wOffset + 9);
    uint8_t  deviceHead = 0;
    deviceHead = v_Buff.at(wOffset + 10);
    uint8_t  status = v_Buff.at(wOffset + 11);
    uint8_t  state = v_Buff.at(wOffset + 30);
    uint16_t lifeTime = v_Buff.at(wOffset + 32);
    uint64_t LBA = M_WordsTo8ByteValue(0, hiLBA, midLBA, lowLBA);
    byte_Swap_16(&lifeTime);
    wOffset += EXT_COMP_ERROR_SIZE;
#if defined _DEBUG
    printf("%x %x %x %x %x %x %x %x %x %d \n", \
        deviceControl, \
        errorField, \
        countField, \
        lowLBA, \
        midLBA, \
        hiLBA, \
        deviceHead, \
        status, \
        state, \
        lifeTime);
#endif
    std::string stateMeaning;
    get_State_Meaning(&stateMeaning, state);

    json_push_back(opcode, json_new_a("Error", hex_String(errorField, 2).c_str()));
    json_push_back(opcode, json_new_a("Count", hex_String(countField, 4).c_str()));
    opensea_parser::set_json_64bit(opcode, "LBA", LBA, false);
    json_push_back(opcode, json_new_i("Device", static_cast<int>(deviceControl)));
    json_push_back(opcode, json_new_a("Status", hex_String(status, 2).c_str()));
    json_push_back(opcode, json_new_a("Ext Comp Error Log State", stateMeaning.c_str()));
    std::ostringstream lifeStr;
    lifeStr << std::dec << lifeTime;
    json_push_back(opcode, json_new_a("Ext Comp Error Log Life Timestamp", lifeStr.str().c_str()));
}
//-----------------------------------------------------------------------------
//
//! \fn CExtComp::parse_Ext_Comp_Opcode()
//
//! \brief
//!   Description: parse one opcode content, which is the command data structures followed by the error data
//
//  Entry:
//! \param opcodeNumber = number of the opcode content, used in the node name
//! \param wOffset = offset of the opcode content in the buffer, moved to the next opcode content on return
//! \param EComp = json node of the structure the opcode content is added to
//
//  Exit:
//!   \return void
//
//---------------------------------------------------------------------------
void CExtComp::parse_Ext_Comp_Opcode(uint32_t opcodeNumber, uint32_t &wOffset, JSONNODE *EComp)
{
    std::ostringstream name;
    name << "Opcode Content " << std::dec << opcodeNumber;
    JSONNODE *opcode = json_new(JSON_NODE);
    json_set_name(opcode, name.str().c_str());

    uint8_t deviceControl = 0;
    for (uint32_t cmdData = 1; cmdData <= EXT_COMP_CMDS_PER_OPCODE; ++cmdData)
    {
        parse_Ext_Comp_Command_Data(cmdData, wOffset, opcode, deviceControl);
    }
    parse_Ext_Comp_Error_Data(wOffset, deviceControl, opcode);

    json_push_back(EComp, opcode);
}//-----------------------------------------------------------------------------
//
//! \fn Ext_Comp::parse_Ext_CompLog()
//
//! \brief
//!   Description: parse the extented Comp Log and set the pareto based on # of ecc errors
//
//  Entry:
//! \param mansterData = Json Node that holds all of the data 
//
//  Exit:
//!   \return eReturnValues eReturnValues::SUCCESS
//
//---------------------------------------------------------------------------
eReturnValues CExtComp::parse_Ext_Comp_Structure(uint32_t structNumber, uint32_t sector, JSONNODE *structureData)
{
    // validate the size before any node is created, so nothing can be left behind on failure
    const size_t requiredSize = static_cast<size_t>(sector) + EXT_COMP_HEADER_SIZE +
        (EXT_COMP_OPCODES_PER_SECTOR * (EXT_COMP_CMDS_PER_OPCODE * EXT_COMP_CMD_SIZE + EXT_COMP_ERROR_SIZE));
    if (v_Buff.size() < requiredSize)
    {
        return eReturnValues::INVALID_LENGTH;
    }

    std::ostringstream name;
    name << "Ext Comp SMART Log Sturcture " << std::dec << structNumber;
    JSONNODE *EComp = json_new(JSON_NODE);
    json_set_name(EComp, name.str().c_str());

    if (sector == 0)
    {
        add_Ext_Comp_Header_Info(EComp);
    }

    uint32_t wOffset = sector + EXT_COMP_HEADER_SIZE;                      // points to the first command data structure
    for (uint32_t opcode = 1; opcode <= EXT_COMP_OPCODES_PER_SECTOR; ++opcode)
    {
        parse_Ext_Comp_Opcode(opcode + (structNumber * EXT_COMP_OPCODES_PER_SECTOR), wOffset, EComp);
    }

    json_push_back(structureData, EComp);
    return eReturnValues::SUCCESS;
}//-----------------------------------------------------------------------------
//
//! \fn Ext_Comp::parse_Ext_CompLog()
//
//! \brief
//!   Description: parse the extented Comp Log and set the pareto based on # of ecc errors
//
//  Entry:
//! \param mansterData = Json Node that holds all of the data 
//
//  Exit:
//!   \return eReturnValues eReturnValues::SUCCESS
//
//---------------------------------------------------------------------------
eReturnValues CExtComp::parse_Ext_Comp_Log(JSONNODE *masterData)
{
    eReturnValues retStatus = eReturnValues::IN_PROGRESS;
    uint32_t sectorNumber = 0;
    JSONNODE *ExtCompData = json_new(JSON_NODE);
    json_set_name(ExtCompData, "Extended Comperhensive SMART Error Log");
    for (uint32_t sector = 0; sector < m_logSize; sector += 512)
    {
        // call the structure for each sector(512) of data
        retStatus = parse_Ext_Comp_Structure(sectorNumber, sector, ExtCompData);
        if (retStatus != eReturnValues::SUCCESS)
        {
            break;
        }
        sectorNumber++;
    }
    json_push_back(masterData, ExtCompData);
    m_status = retStatus;
    return  retStatus;
}

