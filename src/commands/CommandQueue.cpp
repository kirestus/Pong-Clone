#include <commands/commandQueue.h>

CommandQueue::CommandQueue()
{
    m_CommandArray[0] = m_pShootBallP1;
    m_CommandArray[1] = m_pShootBallP2;
}

/////////////////////////////////////////////////////////

CommandQueue::~CommandQueue()
{
    for(Command* command : m_CommandArray)
    {
        delete command;
    }
}

/////////////////////////////////////////////////////////

void CommandQueue::QueueCommand(Command* pCommand)
{
    m_Command_queue.emplace(pCommand);
}


/////////////////////////////////////////////////////////

void CommandQueue::ProcessCommands(const DataStruct &rTuple)
{
    while (!m_Command_queue.empty()) 
    {
        m_Command_queue.front()->execute(rTuple);
        m_Command_queue.pop();
    }
}
