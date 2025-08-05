(require 'dap-mode)
(require 'project)


(dap-register-debug-template
 "Underworld"
 (let* ((root (project-root (project-current)))
        (bin-dir (expand-file-name "bin/Debug" root)))
   (list :type "cppdbg"
         :request "launch"
         :name "Underworld"
         :MIMode "gdb"
         :miDebuggerPath "/usr/bin/gdb"
         :program (expand-file-name "underworld" bin-dir)
         :cwd bin-dir)))

(dap-register-debug-template
 "Editor"
 (let* ((root (project-root (project-current)))
        (bin-dir (expand-file-name "bin/Debug" root)))
   (list :type "cppdbg"
         :request "launch"
         :name "Editor"
         :MIMode "gdb"
         :miDebuggerPath "/usr/bin/gdb"
         :program (expand-file-name "editor" bin-dir)
         :cwd bin-dir)))

(provide 'dap-templates)
