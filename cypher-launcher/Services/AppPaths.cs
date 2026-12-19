using System;
using System.IO;
using System.Text.Json;

namespace Services
{
    public static class AppPaths
    {

        public static void Initialize()
        {
            InitializeFolders();
        }

        public static string GetDefaultProjectName()
        {
            int defaultIndex = 0;
            while
            (
                File.Exists(Path.Combine(ProjectsPath,
                "project_" + defaultIndex + ".meta"
                )
            )
            ) ++defaultIndex;

            return "project_" + defaultIndex;
        }

        public static string ProjectsPath => Path.GetFullPath
        (
            Path.Combine(Path.GetDirectoryName(Environment.ProcessPath)!, "../../../../cypher-launcher/Projects")
        );



        public static bool AddProject(MetaFile metaFile)
        {
            string metaPath = Path.Combine(ProjectsPath, metaFile.Name + ".meta");

            if (File.Exists(metaFile.DirectoryPath))
            {
                return false;
            }
            else
            {
                Directory.CreateDirectory(metaFile.DirectoryPath);
                Directory.CreateDirectory(metaFile.DirectoryPath + "/models");
                Directory.CreateDirectory(metaFile.DirectoryPath + "/shaders");
                Directory.CreateDirectory(metaFile.DirectoryPath + "/scripts");

                File.WriteAllText(
            metaPath,
            JsonSerializer.Serialize(metaFile)
        );
                return true;
            }


        }

        private static void InitializeFolders()
        {
            if (!Directory.Exists(ProjectsPath))
            {
                Directory.CreateDirectory(ProjectsPath); // creates all folders in path
            }
        }
    }
}
