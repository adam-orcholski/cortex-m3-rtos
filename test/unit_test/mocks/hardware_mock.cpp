#include "hardware_mock.hpp"

#include "config/config.hpp"

namespace
{
    volatile kernel::internal::hardware::task::Context * current_task_context = nullptr;
    volatile kernel::internal::hardware::task::Context * next_task_context = nullptr;
    uint32_t process_stack_pointer = 0U;
}

namespace kernel::hardware
{
    namespace interrupt
    {
        namespace priority
        {
            void set(
                int32_t    a_vendor_interrupt_id,
                Preemption a_preemption_priority,
                Sub        a_sub_priority)
            {
                mock("hardware").actualCall("interrupt::priority::set")
                    .withIntParameter("id", a_vendor_interrupt_id)
                    .withIntParameter("preemption", static_cast<int>(a_preemption_priority))
                    .withIntParameter("sub", static_cast<int>(a_sub_priority));
            }
        }

        void enable(int32_t a_vendor_interrupt_id)
        {
            mock("hardware").actualCall("interrupt::enable")
                .withIntParameter("id", a_vendor_interrupt_id);
        }

        void wait()
        {
            mock("hardware").actualCall("interrupt::wait");
        }
    }

    namespace critical_section
    {
        void enter(Context & a_context, interrupt::priority::Preemption a_preemption_priority)
        {
            mock("hardware").actualCall("critical_section::enter")
                .withIntParameter("preemption", static_cast<int>(a_preemption_priority));
            a_context.m_local_data = static_cast<uint32_t>(a_preemption_priority);
        }

        void leave(Context & a_context)
        {
            mock("hardware").actualCall("critical_section::leave");
            (void)a_context;
        }
    }

    namespace debug
    {
        void putChar(char c)
        {
            mock("hardware").actualCall("debug::putChar")
                .withIntParameter("c", static_cast<int>(c));
        }

        void print(const char * s)
        {
            mock("hardware").actualCall("debug::print")
                .withPointerParameter("s", const_cast<char *>(s));
        }

        void setBreakpoint()
        {
            mock("hardware").actualCall("debug::setBreakpoint");
        }
    }
}

namespace kernel::internal::hardware
{
    void syscall(SyscallId a_id)
    {
        mock("hardware").actualCall("syscall")
            .withIntParameter("id", static_cast<int>(a_id));
    }

    void init()
    {
        mock("hardware").actualCall("init");
    }

    void start()
    {
        mock("hardware").actualCall("start");
    }

    namespace sp
    {
        uint32_t get()
        {
            mock("hardware").actualCall("sp::get");
            return process_stack_pointer;
        }

        void set(uint32_t a_new_sp)
        {
            mock("hardware").actualCall("sp::set")
                .withUnsignedIntParameter("sp", a_new_sp);
            process_stack_pointer = a_new_sp;
        }
    }

    namespace context::current
    {
        void set(volatile task::Context * a_context)
        {
            mock("hardware").actualCall("context::current::set")
                .withPointerParameter("context", const_cast<task::Context *>(a_context));
            current_task_context = a_context;
        }
    }

    namespace context::next
    {
        void set(volatile task::Context * a_context)
        {
            mock("hardware").actualCall("context::next::set")
                .withPointerParameter("context", const_cast<task::Context *>(a_context));
            next_task_context = a_context;
        }
    }

    namespace utility
    {
        void memoryBarrier()
        {
            mock("hardware").actualCall("memoryBarrier");
        }
    }
}

namespace kernel::internal::hardware::task
{
    void Stack::init(uint32_t a_routine_address) volatile
    {
        mock("hardware").actualCall("Stack::init")
            .withUnsignedIntParameter("routine", a_routine_address);

        constexpr uint32_t default_general_purpose_register_value = 0xCDCDCDCDU;
        constexpr uint32_t default_link_register_value = 0xFFFFFFFFU;
        constexpr uint32_t program_status_register_value = 0x01000000U;

        m_data[stack_size - 8U] = default_general_purpose_register_value;
        m_data[stack_size - 7U] = default_general_purpose_register_value;
        m_data[stack_size - 6U] = default_general_purpose_register_value;
        m_data[stack_size - 5U] = default_general_purpose_register_value;
        m_data[stack_size - 4U] = default_general_purpose_register_value;
        m_data[stack_size - 3U] = default_link_register_value;
        m_data[stack_size - 2U] = a_routine_address;
        m_data[stack_size - 1U] = program_status_register_value;
    }

    uint32_t Stack::getStackPointer() volatile
    {
        mock("hardware").actualCall("Stack::getStackPointer");
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&m_data[stack_size - 8U]));
    }
}
