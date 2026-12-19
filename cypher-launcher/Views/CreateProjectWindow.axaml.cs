using Avalonia.Controls;
using Avalonia.Interactivity;
using Services;
using System;
using System.Diagnostics;
using System.IO;
using Avalonia.Platform.Storage;

namespace cypher_launcher.Views;

public partial class CreateProjectWindow : Window
{
    public CreateProjectWindow()
    {
        InitializeComponent();
    }

    private async void OnBrowseDirectoryClick(object? sender, RoutedEventArgs e)
    {
        var topLevel = TopLevel.GetTopLevel(this);
        if (topLevel is null) return;


        var startFolder = await topLevel.StorageProvider.TryGetFolderFromPathAsync(AppPaths.ProjectsPath);

        var folders = await topLevel.StorageProvider.OpenFolderPickerAsync(new FolderPickerOpenOptions
        {
            Title = "Select Project Directory",
            AllowMultiple = false,
            SuggestedStartLocation = startFolder
        });

        if (folders.Count > 0)
        {
            DirectoryBox.Text = folders[0].Path.LocalPath;
        }
    }

    private void OnCreateClick(object sender, RoutedEventArgs e)
    {
        // Return a result if using ShowDialog
        if (NameBox.Text == null || DirectoryBox.Text == null)
            Close(false);
        else
        {
            AppPaths.AddProject
            (new MetaFile
            {
                Name = NameBox.Text.Trim() ?? "",
                DirectoryPath = Path.Combine
            (
                DirectoryBox.Text ?? AppPaths.ProjectsPath,
                NameBox.Text.Trim() ?? AppPaths.GetDefaultProjectName()
            )
            }
        );
        }

        Close(true);
    }

    private void OnCancelClick(object sender, RoutedEventArgs e)
    {
        Close(false);
    }
}
